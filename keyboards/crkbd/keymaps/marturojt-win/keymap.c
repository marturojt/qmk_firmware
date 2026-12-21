/*
Copyright 2019 @foostan
Copyright 2020 Drashna Jaelre <@drashna>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include QMK_KEYBOARD_H
#include "pet.h"


enum custom_layers {
  _QWERTY,
  _LOWER,
  _RAISE,
  _ADJUST,
};

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
  [_QWERTY] = LAYOUT_split_3x6_3(
  //,-----------------------------------------------------.                    ,-----------------------------------------------------.
      LT(_ADJUST,KC_ESC),KC_Q,KC_W,KC_E,  KC_R,    KC_T,                         KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_BSPC,
  //|--------+--------+--------+--------+--------+--------|                    |--------+--------+--------+--------+--------+--------|
      LCTL_T(KC_TAB),KC_A,KC_S,  KC_D,    KC_F,    KC_G,                         KC_H,    KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT,
  //|--------+--------+--------+--------+--------+--------|                    |--------+--------+--------+--------+--------+--------|
      KC_LSFT, KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,                         KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH, SC_SENT,
  //|--------+--------+--------+--------+--------+--------+--------|  |--------+--------+--------+--------+--------+--------+--------|
                                     KC_LGUI, KC_LALT, LT(_LOWER,KC_SPC),LT(_RAISE,KC_SPC),KC_RALT,MO(_ADJUST)
                                      //`--------------------------'  `--------------------------'

  ),

  [_LOWER] = LAYOUT_split_3x6_3(
  //,-----------------------------------------------------.                    ,-----------------------------------------------------.
      KC_ESC,  KC_1,    KC_2,    KC_3,    KC_4,    KC_5,                         KC_6,    KC_7,    KC_8,    KC_9,    KC_0, KC_BSPC,
  //|--------+--------+--------+--------+--------+--------|                    |--------+--------+--------+--------+--------+--------|
      KC_LCTL, KC_TRNS, KC_TRNS, KC_TRNS, C(G(KC_LEFT)),C(G(KC_RGHT)),           KC_INS,  KC_HOME,KC_PGUP,C(S(KC_TAB)),KC_UP,LCTL(KC_TAB),
  //|--------+--------+--------+--------+--------+--------|                    |--------+--------+--------+--------+--------+--------|
      KC_LSFT, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, LSFT(KC_DEL),                 KC_DEL,  KC_END, KC_PGDN, KC_LEFT, KC_DOWN, KC_RGHT,
  //|--------+--------+--------+--------+--------+--------+--------|  |--------+--------+--------+--------+--------+--------+--------|
                                          KC_TRNS, KC_TRNS, KC_TRNS,    KC_TRNS, KC_TRNS, KC_RGUI
                                      //`--------------------------'  `--------------------------'
  ),

  [_RAISE] = LAYOUT_split_3x6_3(
  //,-----------------------------------------------------.                    ,-----------------------------------------------------.
      KC_TILD, KC_EXLM, KC_AT,   KC_HASH, KC_DLR,  KC_PERC,                      KC_CIRC, KC_AMPR, KC_ASTR, KC_LPRN, KC_RPRN, KC_BSPC,
  //|--------+--------+--------+--------+--------+--------|                    |--------+--------+--------+--------+--------+--------|
      KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,                        KC_MINS, KC_EQL,  KC_LBRC, KC_RBRC, KC_BSLS, KC_GRV,
  //|--------+--------+--------+--------+--------+--------|                    |--------+--------+--------+--------+--------+--------|
      KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,                       KC_UNDS, KC_PLUS, KC_LCBR, KC_RCBR, KC_PIPE, KC_TILD,
  //|--------+--------+--------+--------+--------+--------+--------|  |--------+--------+--------+--------+--------+--------+--------|
                                          KC_TRNS, KC_TRNS, KC_TRNS,    KC_TRNS, KC_TRNS, KC_RGUI
                                      //`--------------------------'  `--------------------------'
  ),

  [_ADJUST] = LAYOUT_split_3x6_3(
  //,-----------------------------------------------------.                    ,-----------------------------------------------------.
      KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS,                      KC_TRNS,    KC_7,   KC_8,  KC_9,   KC_TRNS,  KC_TRNS,
  //|--------+--------+--------+--------+--------+--------|                    |--------+--------+--------+--------+--------+--------|
      RGB_HUI, KC_MPRV, KC_MPLY, KC_MNXT, RGB_M_P, KC_TRNS,                      KC_TRNS,    KC_4,   KC_5,  KC_6,   KC_TRNS,  CW_TOGG,
  //|--------+--------+--------+--------+--------+--------|                    |--------+--------+--------+--------+--------+--------|
      RGB_HUD, KC_VOLD, KC_VOLU, KC_MUTE, RGB_M_SW,KC_TRNS,                      KC_0,       KC_1,   KC_2,  KC_3,   KC_TRNS,  KC_TRNS,
  //|--------+--------+--------+--------+--------+--------+--------|  |--------+--------+--------+--------+--------+--------+--------|
                                          KC_TRNS, KC_TRNS, KC_TRNS,    KC_TRNS, KC_TRNS, KC_TRNS
                                      //`--------------------------'  `--------------------------'
  )
  
};

// Right Shift / Enter (Space Cadet): Enter is only sent if the key is
// released within this window without pressing another key. A short window
// reduces accidental Enters when Shift is released just before the letter.
#define SC_SENT_TAPPING_TERM 120

uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
  switch (keycode) {
    case SC_SENT:
      return SC_SENT_TAPPING_TERM;
    default:
      return TAPPING_TERM;
  }
}

#ifdef OLED_ENABLE
oled_rotation_t oled_init_user(oled_rotation_t rotation) {
  // Both screens in portrait (32x128): status on the left, the pup on the right.
  // If one of them shows upside down, use OLED_ROTATION_90 for that half.
  return OLED_ROTATION_270;
}

//
// Render left OLED display: 5 characters per line, 16 lines
//
static void render_status(void) {
    // WPM
    oled_set_cursor(1, 0);
    oled_write_P(PSTR("WPM"), false);
    oled_set_cursor(1, 1);
    oled_write(get_u8_str(get_current_wpm(), '0'), false);

    oled_set_cursor(0, 3);
    oled_write_P(PSTR("-----"), false);

    // Caps Lock / Caps Word, shown inverted while on
    oled_set_cursor(0, 4);
    oled_write_P(PSTR("CAPS"), false);
    oled_set_cursor(0, 5);
    if (host_keyboard_led_state().caps_lock) {
        oled_write_P(PSTR("LOCK"), true);
    } else if (is_caps_word_on()) {
        oled_write_P(PSTR("WORD"), true);
    } else {
        oled_write_P(PSTR("  - "), false);
    }

    oled_set_cursor(0, 7);
    oled_write_P(PSTR("-----"), false);

    // All layers listed, the active one inverted
    static const char PROGMEM names[][6] = {"BASE ", "LOWER", "RAISE", "ADJ  "};
    uint8_t layer = get_highest_layer(layer_state);
    for (uint8_t i = 0; i < 4; i++) {
        oled_set_cursor(0, 9 + i * 2);
        oled_write_P(names[i], i == layer);
    }
}

bool oled_task_user(void) {
    if (is_keyboard_master()) {
		render_status();
    } else {
        pet_render();
    }
	return false;
}
#endif // OLED_ENABLE
