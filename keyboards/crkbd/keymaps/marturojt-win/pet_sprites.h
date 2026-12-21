#pragma once

// Generated from the ASCII sprites in the preview page. Bit (w-1-i) of a row is column i.

// DOG_TOP: 18x10
//   ...........####...
//   ..........######..
//   ..........##.####.
//   ..........#.######
//   ..........#.#####.
//   ...........#.###..
//   .........#######..
//   ..##############..
//   ..#############...
//   ..#############...
static const uint32_t PROGMEM DOG_TOP[] = {0x00078, 0x000FC, 0x000DE, 0x000BF, 0x000BE, 0x0005C, 0x001FC, 0x0FFFC, 0x0FFF8, 0x0FFF8};
#define DOG_TOP_W 18
#define DOG_TOP_H 10

// DOG_LEGS_A: 18x2
//   ..##.##....##.##..
//   ..#...#....#...#..
static const uint32_t PROGMEM DOG_LEGS_A[] = {0x0D86C, 0x08844};
#define DOG_LEGS_A_W 18
#define DOG_LEGS_A_H 2

// DOG_LEGS_B: 18x2
//   ...##.......##....
//   ...##.......##....
static const uint32_t PROGMEM DOG_LEGS_B[] = {0x06030, 0x06030};
#define DOG_LEGS_B_W 18
#define DOG_LEGS_B_H 2

// DOG_SIT: 18x12
//   ...........####...
//   ..........######..
//   ..........##.####.
//   ..........#.######
//   ..........#.#####.
//   ...........#.###..
//   ........#######...
//   .......########...
//   .#.....########...
//   ..#....#########..
//   ...#...#########..
//   ....######.##.##..
static const uint32_t PROGMEM DOG_SIT[] = {0x00078, 0x000FC, 0x000DE, 0x000BF, 0x000BE, 0x0005C, 0x003F8, 0x007F8, 0x107F8, 0x087FC, 0x047FC, 0x03F6C};
#define DOG_SIT_W 18
#define DOG_SIT_H 12

// HOUSE: 20x14
//   .........##.........
//   .......######.......
//   .....##########.....
//   ...##############...
//   .##################.
//   ####################
//   .#................#.
//   .#.....######.....#.
//   .#....#......#....#.
//   .#...#........#...#.
//   .#...#........#...#.
//   .#...#........#...#.
//   .#...#........#...#.
//   ####################
static const uint32_t PROGMEM HOUSE[] = {0x00600, 0x01F80, 0x07FE0, 0x1FFF8, 0x7FFFE, 0xFFFFF, 0x40002, 0x41F82, 0x42042, 0x44022, 0x44022, 0x44022, 0x44022, 0xFFFFF};
#define HOUSE_W 20
#define HOUSE_H 14

// BALL: 4x4
//   .##.
//   ####
//   ####
//   .##.
static const uint32_t PROGMEM BALL[] = {0x6, 0xF, 0xF, 0x6};
#define BALL_W 4
#define BALL_H 4

// BONE: 7x3
//   ##...##
//   #######
//   ##...##
static const uint32_t PROGMEM BONE[] = {0x63, 0x7F, 0x63};
#define BONE_W 7
#define BONE_H 3

// HEART: 5x4
//   .#.#.
//   #####
//   .###.
//   ..#..
static const uint32_t PROGMEM HEART[] = {0x0A, 0x1F, 0x0E, 0x04};
#define HEART_W 5
#define HEART_H 4

// Z_BIG: 4x4
//   ####
//   ..#.
//   .#..
//   ####
static const uint32_t PROGMEM Z_BIG[] = {0xF, 0x2, 0x4, 0xF};
#define Z_BIG_W 4
#define Z_BIG_H 4

// Z_SMALL: 3x3
//   ###
//   .#.
//   ###
static const uint32_t PROGMEM Z_SMALL[] = {0x7, 0x2, 0x7};
#define Z_SMALL_W 3
#define Z_SMALL_H 3

// SUN: 5x5
//   .###.
//   #####
//   #####
//   #####
//   .###.
static const uint32_t PROGMEM SUN[] = {0x0E, 0x1F, 0x1F, 0x1F, 0x0E};
#define SUN_W 5
#define SUN_H 5

// MOON: 7x7
//   ..###..
//   .##....
//   ##.....
//   ##.....
//   ##.....
//   .##....
//   ..###..
static const uint32_t PROGMEM MOON[] = {0x1C, 0x30, 0x60, 0x60, 0x60, 0x30, 0x1C};
#define MOON_W 7
#define MOON_H 7

// CLOUD: 9x3
//   ...##....
//   ..####.#.
//   #########
static const uint32_t PROGMEM CLOUD[] = {0x030, 0x07A, 0x1FF};
#define CLOUD_W 9
#define CLOUD_H 3

// Night sky for the 32x128 portrait screen: fixed star positions (x, y), clear of the moon
static const uint8_t PROGMEM STARS[][2] = {{13, 4}, {21, 6}, {4, 16}, {16, 9}, {6, 21}, {21, 20}, {9, 32}, {22, 35}, {6, 38}, {22, 42}, {9, 45}, {27, 51}, {5, 56}, {24, 55}, {10, 67}, {16, 68}, {2, 76}, {27, 76}, {15, 86}, {21, 88}, {1, 94}, {16, 95}};
