#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

#include <stdint.h>
#include <string.h>

#define DISPLAY_COLUMNS 16
#define DISPLAY_ROWS 2
#define CHARACTER_WIDTH 5
#define CHARACTER_HEIGHT 8
#define PLAY_WIDTH (DISPLAY_COLUMNS * CHARACTER_WIDTH)
#define PLAY_HEIGHT (DISPLAY_ROWS * CHARACTER_HEIGHT)
#define PADDLE_HEIGHT 6
#define LEFT_PADDLE_X 2
#define RIGHT_PADDLE_X (PLAY_WIDTH - 2)
#define BALL_STEP_X 2
#define GAME_TICK_MS 180
#define PONG_GLYPH_COUNT 7
#define BALL_GLYPH 4
#define LEFT_BALL_GLYPH 5
#define RIGHT_BALL_GLYPH 6

LiquidCrystal_I2C lcd(0x27, DISPLAY_COLUMNS, DISPLAY_ROWS);

typedef struct {
    int ball_x;
    int ball_y;
    int ball_dx;
    int ball_dy;
    int left_paddle_y;
    int right_paddle_y;
    unsigned int serve_count;
} PongGame;

typedef struct {
    uint8_t screen_known;
    uint8_t cell_codes[DISPLAY_ROWS][DISPLAY_COLUMNS];
    uint8_t glyphs[PONG_GLYPH_COUNT][CHARACTER_HEIGHT];
    uint8_t glyph_valid[PONG_GLYPH_COUNT];
} LCDRenderCache;

static PongGame game;
static LCDRenderCache render_cache;
static unsigned long last_update;

static void serve_ball(PongGame *game, int direction)
{
    game->ball_x = PLAY_WIDTH / 2;
    game->ball_y = PLAY_HEIGHT / 2;
    game->ball_dx = direction * BALL_STEP_X;
    game->ball_dy = game->serve_count++ % 2 == 0 ? 1 : -1;
}

static void initialize_game(PongGame *game)
{
    memset(game, 0, sizeof(*game));
    game->left_paddle_y = (PLAY_HEIGHT - PADDLE_HEIGHT) / 2;
    game->right_paddle_y = game->left_paddle_y;
    serve_ball(game, 1);
}

static void move_paddle_toward(int *paddle_y, int target_y)
{
    int max_y = PLAY_HEIGHT - PADDLE_HEIGHT;
    int desired_y = target_y - PADDLE_HEIGHT / 2;
    if (desired_y < 0) {
        desired_y = 0;
    } else if (desired_y > max_y) {
        desired_y = max_y;
    }

    int distance = desired_y - *paddle_y;
    if (distance > 2) {
        distance = 2;
    } else if (distance < -2) {
        distance = -2;
    }
    *paddle_y += distance;
}

static void move_paddles(PongGame *game)
{
    if (game->ball_dx < 0) {
        move_paddle_toward(&game->left_paddle_y, game->ball_y);
    } else {
        move_paddle_toward(&game->right_paddle_y, game->ball_y);
    }
}

static void bounce_from_paddle(PongGame *game, int paddle_y, int hit_y)
{
    int hit_position = hit_y - paddle_y;
    if (hit_position < PADDLE_HEIGHT / 3) {
        game->ball_dy = -1;
    } else if (hit_position >= PADDLE_HEIGHT * 2 / 3) {
        game->ball_dy = 1;
    } else {
        game->ball_dy = -game->ball_dy;
    }
    game->ball_dx = -game->ball_dx;
}

static void update_game(PongGame *game)
{
    move_paddles(game);

    int next_y = game->ball_y + game->ball_dy;
    if (next_y < 0 || next_y >= PLAY_HEIGHT) {
        game->ball_dy = -game->ball_dy;
        next_y = game->ball_y + game->ball_dy;
    }

    int next_x = game->ball_x + game->ball_dx;
    if (game->ball_dx < 0 && next_x <= LEFT_PADDLE_X) {
        if (next_y >= game->left_paddle_y
            && next_y < game->left_paddle_y + PADDLE_HEIGHT) {
            bounce_from_paddle(game, game->left_paddle_y, next_y);
        } else {
            serve_ball(game, 1);
            return;
        }
    } else if (game->ball_dx > 0 && next_x >= RIGHT_PADDLE_X) {
        if (next_y >= game->right_paddle_y
            && next_y < game->right_paddle_y + PADDLE_HEIGHT) {
            bounce_from_paddle(game, game->right_paddle_y, next_y);
        } else {
            serve_ball(game, -1);
            return;
        }
    }

    game->ball_x = next_x;
    game->ball_y = next_y;
}

static void set_glyph_pixel(
    uint8_t glyphs[PONG_GLYPH_COUNT][CHARACTER_HEIGHT],
    uint8_t glyph, int x, int y)
{
    if (x >= 0 && x < PLAY_WIDTH && y >= 0 && y < PLAY_HEIGHT) {
        uint8_t pixel_row = (uint8_t)(y % CHARACTER_HEIGHT);
        uint8_t pixel_bit = (uint8_t)(CHARACTER_WIDTH - 1 - x % CHARACTER_WIDTH);
        glyphs[glyph][pixel_row] |= (uint8_t)(1U << pixel_bit);
    }
}

static void add_paddle(uint8_t cell_codes[DISPLAY_ROWS][DISPLAY_COLUMNS],
                       uint8_t glyphs[PONG_GLYPH_COUNT][CHARACTER_HEIGHT],
                       uint8_t glyph_used[PONG_GLYPH_COUNT],
                       uint8_t first_glyph,
                       int x, int y)
{
    for (int offset = 0; offset < PADDLE_HEIGHT; offset++) {
        int pixel_y = y + offset;
        uint8_t row = (uint8_t)(pixel_y / CHARACTER_HEIGHT);
        uint8_t column = (uint8_t)(x / CHARACTER_WIDTH);
        uint8_t glyph = (uint8_t)(first_glyph + row - y / CHARACTER_HEIGHT);
        set_glyph_pixel(glyphs, glyph, x, pixel_y);
        glyph_used[glyph] = 1;
        cell_codes[row][column] = glyph;
    }
}

static void write_cell(uint8_t column, uint8_t row, uint8_t value)
{
    lcd.setCursor(column, row);
    lcd.write(value);
}

static void draw_playfield(const PongGame *game, LCDRenderCache *cache)
{
    uint8_t cell_codes[DISPLAY_ROWS][DISPLAY_COLUMNS];
    uint8_t glyphs[PONG_GLYPH_COUNT][CHARACTER_HEIGHT] = { { 0 } };
    uint8_t glyph_used[PONG_GLYPH_COUNT] = { 0 };
    uint8_t glyph_changed[PONG_GLYPH_COUNT] = { 0 };
    memset(cell_codes, ' ', sizeof(cell_codes));

    add_paddle(cell_codes, glyphs, glyph_used, 0,
               LEFT_PADDLE_X, game->left_paddle_y);
    add_paddle(cell_codes, glyphs, glyph_used, 2,
               RIGHT_PADDLE_X, game->right_paddle_y);

    uint8_t ball_row = (uint8_t)(game->ball_y / CHARACTER_HEIGHT);
    uint8_t ball_column = (uint8_t)(game->ball_x / CHARACTER_WIDTH);
    set_glyph_pixel(glyphs, BALL_GLYPH, game->ball_x, game->ball_y);
    uint8_t paddle_glyph = cell_codes[ball_row][ball_column];
    if (paddle_glyph < 4) {
        uint8_t combined_glyph = paddle_glyph < 2
            ? LEFT_BALL_GLYPH
            : RIGHT_BALL_GLYPH;
        for (uint8_t row = 0; row < CHARACTER_HEIGHT; row++) {
            glyphs[combined_glyph][row] =
                glyphs[paddle_glyph][row] | glyphs[BALL_GLYPH][row];
        }
        glyph_used[combined_glyph] = 1;
        cell_codes[ball_row][ball_column] = combined_glyph;
    } else {
        glyph_used[BALL_GLYPH] = 1;
        cell_codes[ball_row][ball_column] = BALL_GLYPH;
    }

    if (!cache->screen_known) {
        lcd.clear();
        memset(cache->cell_codes, ' ', sizeof(cache->cell_codes));
        cache->screen_known = 1;
    }

    for (uint8_t glyph = 0; glyph < PONG_GLYPH_COUNT; glyph++) {
        if (glyph_used[glyph]
            && (!cache->glyph_valid[glyph]
                || memcmp(cache->glyphs[glyph], glyphs[glyph],
                          CHARACTER_HEIGHT) != 0)) {
            glyph_changed[glyph] = 1;
        }
    }

    for (uint8_t row = 0; row < DISPLAY_ROWS; row++) {
        for (uint8_t column = 0; column < DISPLAY_COLUMNS; column++) {
            uint8_t old_code = cache->cell_codes[row][column];
            if (old_code < PONG_GLYPH_COUNT && glyph_changed[old_code]) {
                write_cell(column, row, ' ');
                cache->cell_codes[row][column] = ' ';
            }
        }
    }

    for (uint8_t glyph = 0; glyph < PONG_GLYPH_COUNT; glyph++) {
        if (glyph_changed[glyph]) {
            lcd.createChar(glyph, glyphs[glyph]);
            memcpy(cache->glyphs[glyph], glyphs[glyph], CHARACTER_HEIGHT);
            cache->glyph_valid[glyph] = 1;
        }
    }

    for (uint8_t row = 0; row < DISPLAY_ROWS; row++) {
        for (uint8_t column = 0; column < DISPLAY_COLUMNS; column++) {
            if (cache->cell_codes[row][column] != cell_codes[row][column]) {
                write_cell(column, row, cell_codes[row][column]);
                cache->cell_codes[row][column] = cell_codes[row][column];
            }
        }
    }
}

void setup()
{
    lcd.init();
    lcd.backlight();
    lcd.noCursor();
    lcd.noBlink();
    initialize_game(&game);
    draw_playfield(&game, &render_cache);
    last_update = millis();
}

void loop()
{
    unsigned long now = millis();
    if (now - last_update >= GAME_TICK_MS) {
        last_update = now;
        update_game(&game);
        draw_playfield(&game, &render_cache);
    }
    delay(1);
}
