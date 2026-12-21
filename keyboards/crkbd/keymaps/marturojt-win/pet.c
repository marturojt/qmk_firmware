/*
 * Tamagotchi-style pet for the right OLED, in portrait (32x128, see
 * oled_init_user in keymap.c). A pup lives at the bottom of the screen next
 * to its dog house, with the sky above it. It tosses its ball up high, gets
 * bones that fall from the sky, scratches, barks, walks around and naps
 * inside the house. When you stop typing for PET_AWAY_MS night falls and it
 * goes to sleep; when you come back it hops out to greet you.
 *
 * Activity comes from last_input_activity_elapsed(), which the slave half
 * receives from the master through SPLIT_ACTIVITY_ENABLE.
 *
 * Integer math only (no floats on AVR). Positions use fixed point:
 * the dog in 1/4 px, the ball and bone in 1/16 px, hearts and Zz in 1/2 px.
 */

#include QMK_KEYBOARD_H
#include "pet.h"
#include "pet_sprites.h"

#ifndef PET_TICK_MS
#    define PET_TICK_MS 100 // one animation step
#endif
#ifndef PET_AWAY_MS
#    define PET_AWAY_MS 60000 // no typing for this long: the pup goes to sleep
#endif
#ifndef PET_SCREEN_OFF_MS
#    define PET_SCREEN_OFF_MS 600000 // no typing for this long: screen off
#endif

#define SCREEN_W 32
#define SCREEN_H 128
#define FLOOR_Y 127
#define DOG_Y 115 // top row of the 12-row dog sprites when standing on the floor
#define HOUSE_X 12
#define HOUSE_Y 113
#define DOG_MAX_X 14
#define DOOR_X 12 // dog x that puts it in front of the door
#define BALL_MAX_X 28
#define BALL_FLOOR 123
#define BONE_FLOOR 124
#define ABS(v) ((v) < 0 ? -(v) : (v))

enum { A_WALK, A_BALL, A_BONE, A_SCRATCH, A_BARK, A_NAP, A_GREET };
enum { P_STAND, P_RUN, P_BARK, P_SIT, P_SCRATCH, P_CHEW, P_HIDDEN };

typedef struct {
    int16_t x2, y2; // 1/2 px
    uint8_t age;
    bool    on;
} particle_t;

static struct {
    int16_t  x4, tx4; // dog position and walk target, 1/4 px
    int8_t   dir;     // 1 = facing right, -1 = facing left
    uint8_t  act;
    uint16_t left; // ticks left in the current activity
    uint8_t  hold; // ticks holding the ball
    uint8_t  chew; // ticks chewing the bone (0 = not there yet)
    uint8_t  hop;  // ticks left in the current jump
    int16_t  bx, by, bvx, bvy; // ball, or the falling bone, 1/16 px
    uint16_t t;
    bool     away, was_away;
} pet;

static particle_t hearts[3];
static particle_t zs[3];
static uint16_t   rng = 1;

// Height of a jump in px, indexed by ticks left
static const uint8_t PROGMEM JUMP[] = {0, 3, 6, 8, 9, 9, 8, 6, 3};
#define JUMP_TICKS (sizeof(JUMP) - 1)

// noinline: with LTO these helpers were being copied into every call site,
// which tripled the size of this file
#define PET_HELPER __attribute__((noinline))

// xorshift16: cheap pseudo random number in [0, n)
static PET_HELPER uint8_t rnd(uint8_t n) {
    rng ^= rng << 7;
    rng ^= rng >> 9;
    rng ^= rng << 8;
    return (uint8_t)(((uint32_t)rng * n) >> 16);
}

static PET_HELPER void px(int16_t x, int16_t y, bool on) {
    if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) return;
    oled_write_pixel(x, y, on);
}

// Draws a sprite. With solid, each row is also cleared between its first and
// last pixel, so the dog hides what is behind it (the dog house).
static PET_HELPER void spr(const uint32_t *rows, uint8_t w, uint8_t h, int16_t x, int16_t y, bool flip, bool solid) {
    for (uint8_t j = 0; j < h; j++) {
        uint32_t r     = pgm_read_dword(&rows[j]);
        int8_t   first = -1, last = -1;
        for (uint8_t i = 0; i < w; i++) {
            if (r & (1UL << (w - 1 - i))) {
                if (first < 0) first = i;
                last = i;
            }
        }
        for (uint8_t i = 0; i < w; i++) {
            bool on = r & (1UL << (w - 1 - i));
            if (on || (solid && i > first && i < last)) px(flip ? x + w - 1 - i : x + i, y + j, on);
        }
    }
}
#define SPR(name, x, y, flip) spr(name, name##_W, name##_H, (x), (y), (flip), false)
#define DOG(name, y) spr(name, name##_W, name##_H, dog_x(), (y), pet.dir < 0, true)

static PET_HELPER int16_t dog_x(void) {
    return pet.x4 >> 2;
}
static PET_HELPER int16_t dog_y(void) {
    return DOG_Y - pgm_read_byte(&JUMP[pet.hop]);
}
static PET_HELPER int16_t mouth_x(void) {
    return pet.dir > 0 ? dog_x() + 17 : dog_x();
}

// Pixel relative to the dog sprite, mirrored when facing left
static PET_HELPER void dpx(uint8_t i, uint8_t j, bool on) {
    px(pet.dir < 0 ? dog_x() + 17 - i : dog_x() + i, dog_y() + j, on);
}

static PET_HELPER void spawn(particle_t *list, uint8_t n, int16_t x, int16_t y) {
    for (uint8_t k = 0; k < n; k++) {
        if (!list[k].on) {
            list[k] = (particle_t){x * 2, y * 2, 0, true};
            return;
        }
    }
}

// Walk toward tx (px) at sp4 (1/4 px per tick). Returns true once there.
static PET_HELPER bool go(int16_t tx, uint8_t sp4) {
    if (tx < 0) tx = 0;
    if (tx > DOG_MAX_X) tx = DOG_MAX_X;
    int16_t d = (tx << 2) - pet.x4;
    if (ABS(d) <= sp4) {
        pet.x4 = tx << 2;
        return true;
    }
    pet.dir = d > 0 ? 1 : -1;
    pet.x4 += pet.dir * sp4;
    return false;
}

static void pick_activity(void) {
    uint8_t r = rnd(100);
    pet.hop   = 0;
    if (r < 30) {
        pet.act  = A_BALL;
        pet.left = 220;
        pet.hold = 12; // starts with the ball in its mouth, then tosses it
    } else if (r < 45) {
        pet.act  = A_BONE;
        pet.left = 250;
        pet.chew = 0;
        pet.bx   = rnd(SCREEN_W - BONE_W) << 4;
        pet.by   = -(BONE_H << 4);
        pet.bvy  = 0;
    } else if (r < 57) {
        pet.act  = A_SCRATCH;
        pet.left = 30;
    } else if (r < 67) {
        pet.act  = A_BARK;
        pet.left = 20;
    } else if (r < 85) {
        pet.act  = A_WALK;
        pet.left = 60;
        pet.tx4  = rnd(DOG_MAX_X + 1) << 2;
    } else {
        pet.act  = A_NAP;
        pet.left = 150;
    }
}

static void draw_dog(uint8_t pose, bool wag) {
    int16_t y    = dog_y();
    bool    half = (pet.t & 3) < 2; // toggles every 2 ticks
    switch (pose) {
        case P_STAND:
        case P_RUN:
        case P_BARK:
            DOG(DOG_TOP, y);
            if (pose == P_RUN && !half) {
                DOG(DOG_LEGS_B, y + 10);
            } else {
                DOG(DOG_LEGS_A, y + 10);
            }
            // tail: up, or wagging between up and down
            if (!wag || half) {
                dpx(0, 5, true);
                dpx(1, 6, true);
            } else {
                dpx(0, 6, true);
                dpx(1, 7, true);
            }
            if (pose == P_BARK && half) dpx(16, 4, false); // mouth open
            break;
        case P_SIT:
        case P_SCRATCH:
        case P_CHEW:
            DOG(DOG_SIT, y);
            if (pose == P_CHEW && half) dpx(15, 5, false);
            if (pose == P_SCRATCH) { // hind leg scratching the ear
                dpx(9, half ? 4 : 5, true);
                dpx(8, half ? 5 : 6, true);
            }
            break;
        default: // P_HIDDEN: napping inside the house
            break;
    }
}

static void draw_background(void) {
    if (pet.away) {
        // night: the moon and twinkling stars
        SPR(MOON, 3, 3, false);
        for (uint8_t k = 0; k < sizeof(STARS) / sizeof(STARS[0]); k++) {
            uint8_t sx = pgm_read_byte(&STARS[k][0]);
            uint8_t sy = pgm_read_byte(&STARS[k][1]);
            if ((k & 1) && (pet.t + sy * 3) % 16 < 2) continue;
            px(sx, sy, true);
        }
    } else {
        // day: sun with alternating rays and three clouds drifting across
        SPR(SUN, 24, 4, false);
        if (pet.t % 10 < 5) {
            px(26, 1, true);
            px(26, 11, true);
            px(21, 6, true);
            px(31, 6, true);
        } else {
            px(22, 2, true);
            px(30, 2, true);
            px(22, 10, true);
            px(30, 10, true);
        }
        int16_t c = (pet.t >> 3) % (SCREEN_W + CLOUD_W);
        SPR(CLOUD, c - CLOUD_W, 22, false);
        SPR(CLOUD, SCREEN_W - c, 44, true);
        SPR(CLOUD, ((pet.t >> 4) + 20) % (SCREEN_W + CLOUD_W) - CLOUD_W, 68, false);
    }
    for (uint8_t x = 0; x < SCREEN_W; x += 2) px(x, FLOOR_Y, true);
    SPR(HOUSE, HOUSE_X, HOUSE_Y, false);
}

static void draw_particles(void) {
    for (uint8_t k = 0; k < 3; k++) {
        particle_t *p = &hearts[k];
        if (!p->on) continue;
        if (++p->age > 60) p->on = false;
        p->y2--;
        SPR(HEART, p->x2 >> 1, p->y2 >> 1, false);
    }
    for (uint8_t k = 0; k < 3; k++) {
        particle_t *p = &zs[k];
        if (!p->on) continue;
        if (++p->age > 90) p->on = false;
        if (p->age & 1) p->y2--;
        p->x2 += (p->age & 16) ? 1 : -1; // drifts side to side as it rises
        if (p->age < 45) {
            SPR(Z_BIG, p->x2 >> 1, p->y2 >> 1, false);
        } else {
            SPR(Z_SMALL, p->x2 >> 1, p->y2 >> 1, false);
        }
    }
}

static void step(void) {
    pet.t++;
    oled_clear();
    draw_background();

    // presence: leaving sends the pup into its house, coming back gets a greeting
    if (pet.away) {
        pet.act  = A_NAP;
        pet.left = 999;
    } else if (pet.was_away) {
        pet.act  = A_GREET;
        pet.left = 45;
        pet.x4   = DOOR_X << 2;
        pet.dir  = -1;
        for (uint8_t k = 0; k < 3; k++) zs[k].on = false;
        for (uint8_t k = 0; k < 3; k++) spawn(hearts, 3, 4 + k * 9, 100 - k * 4);
    }
    pet.was_away = pet.away;

    if (pet.hop) pet.hop--;

    uint8_t pose = P_STAND;
    bool    wag  = false;

    switch (pet.act) {
        case A_WALK:
            pose = go(pet.tx4 >> 2, 3) ? P_STAND : P_RUN;
            if (pose == P_STAND && pet.left > 20) pet.left = 20;
            break;

        case A_BALL: {
            if (pet.hold > 0) {
                pet.hold--;
                wag    = true;
                pet.bx = (pet.dir > 0 ? mouth_x() : mouth_x() - 3) << 4;
                pet.by = (dog_y() + 2) << 4;
                if (pet.hold == 0) { // toss it up high
                    pet.bvx = (dog_x() < DOG_MAX_X / 2 ? 1 : -1) * (6 + rnd(14));
                    pet.bvy = -(96 + rnd(32));
                }
            } else {
                pet.bvy += 6; // gravity
                pet.bx += pet.bvx;
                pet.by += pet.bvy;
                if (pet.by >= (BALL_FLOOR << 4)) { // bounce on the floor, losing energy
                    pet.by  = BALL_FLOOR << 4;
                    pet.bvy = -(pet.bvy * 10) / 16;
                    pet.bvx = (pet.bvx * 14) / 16;
                    if (ABS(pet.bvy) < 13) pet.bvy = 0;
                }
                if (pet.bx <= 0 || pet.bx >= (BALL_MAX_X << 4)) {
                    pet.bvx = -pet.bvx;
                    pet.bx  = pet.bx <= 0 ? 0 : (BALL_MAX_X << 4);
                }
                int16_t ball_x = pet.bx >> 4;
                int16_t ball_y = pet.by >> 4;
                pose           = go(ball_x > dog_x() + 9 ? ball_x - 15 : ball_x + 2, 5) ? P_STAND : P_RUN;
                bool near      = ABS(mouth_x() - (ball_x + 2)) < 4 && pet.bvy >= 0;
                // jump for it as it comes down, catch it at mouth height
                if (near && !pet.hop && ball_y > DOG_Y - 16 && ball_y < DOG_Y - 4) pet.hop = JUMP_TICKS;
                if (near && ball_y >= dog_y() - 1) pet.hold = 22;
            }
            break;
        }

        case A_BONE: {
            bool landed = pet.by >= (BONE_FLOOR << 4);
            if (!landed) { // falling from the sky
                pet.bvy += 3;
                pet.by += pet.bvy;
                if (pet.by > (BONE_FLOOR << 4)) pet.by = BONE_FLOOR << 4;
            }
            if (pet.chew == 0) {
                int16_t bone_x = pet.bx >> 4;
                bool    right  = bone_x + 3 > dog_x() + 9;
                pose           = go(right ? bone_x - 14 : bone_x + 1, 5) ? P_STAND : P_RUN;
                if (pose == P_STAND) {
                    pet.dir = right ? 1 : -1;
                    if (landed) pet.chew = 70;
                }
            } else {
                pose   = P_CHEW;
                pet.bx = (pet.dir > 0 ? dog_x() + 13 : dog_x() - 2) << 4;
                pet.by = (DOG_Y + 5) << 4;
                if (--pet.chew == 1) {
                    pet.left = 1;
                    spawn(hearts, 3, dog_x() + 3, DOG_Y - 6);
                    spawn(hearts, 3, dog_x() + 11, DOG_Y - 10);
                }
            }
            break;
        }

        case A_SCRATCH:
            pose = P_SCRATCH;
            break;

        case A_BARK:
            pose = P_BARK;
            wag  = true;
            if ((pet.t & 3) < 2) { // sound lines fanning up from the mouth
                int16_t mx = mouth_x();
                int8_t  d  = pet.dir;
                int16_t y  = dog_y();
                px(mx, y - 2, true);
                px(mx - 2 * d, y - 4, true);
                px(mx + d, y - 4, true);
                px(mx - 4 * d, y - 6, true);
                px(mx + 2 * d, y - 6, true);
            }
            break;

        case A_GREET:
            pose = (pet.t & 7) < 4 ? P_BARK : P_STAND;
            wag  = true;
            if (!pet.hop) pet.hop = JUMP_TICKS;
            break;

        default: // A_NAP: goes into the house, Zz float out over the roof
            if (go(DOOR_X, 5)) {
                pose = P_HIDDEN;
                if (pet.t % 30 == 0) spawn(zs, 3, HOUSE_X + 12, HOUSE_Y - 6);
            } else {
                pose = P_RUN;
            }
            break;
    }

    draw_dog(pose, wag);
    if (pet.act == A_BALL) SPR(BALL, pet.bx >> 4, pet.by >> 4, false);
    if (pet.act == A_BONE) SPR(BONE, pet.bx >> 4, pet.by >> 4, false);
    draw_particles();

    if (--pet.left == 0) pick_activity();
}

void pet_render(void) {
    static uint16_t tick_timer;
    static bool     started;

    uint32_t idle = last_input_activity_elapsed();
    if (idle > PET_SCREEN_OFF_MS) {
        oled_off();
        return;
    }
    if (!started) {
        started = true;
        rng     = timer_read() | 1;
        pet.x4  = 2 << 2;
        pet.dir = 1;
        pick_activity();
    }
    if (timer_elapsed(tick_timer) < PET_TICK_MS) return;
    tick_timer = timer_read();

    pet.away = idle > PET_AWAY_MS;
    step();
}
