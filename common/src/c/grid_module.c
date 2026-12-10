#include "grid_module.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#include "grid_lua_api.h"
#include "grid_protocol.h"
#include "grid_ui_button.h"
#include "grid_ui_encoder.h"
#include "grid_ui_endless.h"
#include "grid_ui_lcd.h"
#include "grid_ui_potmeter.h"
#include "grid_ui_system.h"
#include "grid_ui_touch.h"

extern struct luaL_Reg* grid_lua_api_gui_lib_reference;

void grid_lua_ui_init(struct grid_lua_model* lua) {

  struct grid_ui_model* ui = &grid_ui_state;

  // Create the element table in the lua state
  grid_lua_create_element_array(lua->L, ui->element_list_length);

  uint8_t countpertype[GRID_PARAMETER_ELEMENT_COUNT] = {0};

  for (int i = 0; i < ui->element_list_length; ++i) {

    struct grid_ui_element* ele = grid_ui_element_find(&grid_ui_state, i);
    assert(ele);

    const char* type = NULL;
    const char* metainit = NULL;
    const luaL_Reg* indexmeta = NULL;

    // clang-format off
    #define GRID_LUA_UI_INIT_ASSIGN(t) \
      type = t##_TYPE; \
      metainit = t##_META_init; \
      indexmeta = t##_INDEX_META;
    // clang-format on

    switch (ele->type) {
    case GRID_PARAMETER_ELEMENT_SYSTEM: {
      GRID_LUA_UI_INIT_ASSIGN(GRID_LUA_S);
    } break;
    case GRID_PARAMETER_ELEMENT_POTMETER: {
      GRID_LUA_UI_INIT_ASSIGN(GRID_LUA_P);
    } break;
    case GRID_PARAMETER_ELEMENT_BUTTON: {
      GRID_LUA_UI_INIT_ASSIGN(GRID_LUA_B);
    } break;
    case GRID_PARAMETER_ELEMENT_ENCODER: {
      GRID_LUA_UI_INIT_ASSIGN(GRID_LUA_E);
    } break;
    case GRID_PARAMETER_ELEMENT_ENDLESS: {
      GRID_LUA_UI_INIT_ASSIGN(GRID_LUA_EP);
    } break;
    case GRID_PARAMETER_ELEMENT_LCD: {
      GRID_LUA_UI_INIT_ASSIGN(GRID_LUA_L);
    } break;
    case GRID_PARAMETER_ELEMENT_TOUCH: {
      GRID_LUA_UI_INIT_ASSIGN(GRID_LUA_T);
    } break;
    default:
      assert(0);
      break;
    }
    assert(type);

    if (countpertype[ele->type] == 0) {

      // Initialize element type metatable and expand its __index
      grid_lua_dostring_unsafe(lua, metainit);
      grid_lua_register_index_meta_for_type(lua->L, type, indexmeta);

      if (ele->type == GRID_PARAMETER_ELEMENT_LCD) {
        grid_lua_register_functions_unsafe(lua, grid_lua_api_gui_lib_reference);
      }

      // Create the event table for the element type
      grid_lua_create_event_array(lua->L, type, ele->event_list_length);
      for (int j = 0; j < ele->event_list_length; ++j) {
        struct grid_ui_event* eve = &ele->event_list[j];
        grid_lua_register_event(lua->L, type, eve->type);
      }
    }

    ++countpertype[ele->type];

    // Initialize element entry and assign the metatable for its type
    grid_lua_register_element(lua->L, i);
    grid_lua_register_index_meta_for_element(lua->L, i, type);
  }
}

void grid_module_po16_ui_init(struct grid_ain_model* ain, struct grid_led_model* led, struct grid_ui_model* ui) {

  // 16 pot, depth of 5, 14bit internal, 7bit result;
  grid_ain_init(ain, 16, 4);
  grid_led_init(led, 16, NULL);
  grid_led_lookup_alloc_identity(led, 0, 16);

  grid_ui_model_init(ui, 16 + 1); // +1 for the system element

  for (uint8_t j = 0; j < 16 + 1; j++) {

    struct grid_ui_element* ele = grid_ui_element_model_init(ui, j);

    if (j < 16) {
      grid_ui_element_potmeter_init(ele);
    } else {
      grid_ui_element_system_init(ele);
    }
  }

  ui->lua_ui_init_callback = grid_lua_ui_init;
}

void grid_module_bu16_ui_init(struct grid_ain_model* ain, struct grid_led_model* led, struct grid_ui_model* ui) {

  // 16 pot, depth of 5, 14bit internal, 7bit result;
  grid_ain_init(ain, 16, 4);
  grid_led_init(led, 16, NULL);
  grid_led_lookup_alloc_identity(led, 0, 16);

  grid_ui_model_init(ui, 16 + 1); // +1 for the system element

  for (uint8_t j = 0; j < 16 + 1; j++) {

    struct grid_ui_element* ele = grid_ui_element_model_init(ui, j);

    if (j < 16) {

      grid_ui_element_button_init(ele);

    } else {

      grid_ui_element_system_init(ele);
    }
  }

  ui->lua_ui_init_callback = grid_lua_ui_init;
}

void grid_module_pbf4_ui_init(struct grid_ain_model* ain, struct grid_led_model* led, struct grid_ui_model* ui) {

  // 16 pot, depth of 5, 14bit internal, 7bit result;
  grid_ain_init(ain, 16, 4);
  grid_led_init(led, 12, NULL);
  grid_led_lookup_alloc_identity(led, 0, 12);

  grid_ui_model_init(ui, 12 + 1); // +1 for the system element

  for (uint8_t j = 0; j < 12 + 1; j++) {

    struct grid_ui_element* ele = grid_ui_element_model_init(ui, j);

    if (j < 8) {
      // potmeter or fader
      grid_ui_element_potmeter_init(ele);

    } else if (j < 12) {

      grid_ui_element_button_init(ele);

    } else {

      grid_ui_element_system_init(ele);
    }
  }

  ui->lua_ui_init_callback = grid_lua_ui_init;
}

void grid_module_ef44_ui_init(struct grid_ain_model* ain, struct grid_led_model* led, struct grid_ui_model* ui) {

  // TODO should be 4 ain channels but indexing is bad in grid_ui_potmeter.c
  grid_ain_init(&grid_ain_state, 8, 4);
  grid_led_init(&grid_led_state, 8, NULL);
  grid_led_lookup_alloc_identity(led, 0, 8);

  grid_ui_model_init(ui, 8 + 1); // +1 for the system element

  for (uint8_t j = 0; j < 8 + 1; j++) {

    struct grid_ui_element* ele = grid_ui_element_model_init(ui, j);

    if (j < 4) {
      grid_ui_element_encoder_init(ele);

    } else if (j < 8) {
      // fader
      grid_ui_element_potmeter_init(ele);

    } else {

      grid_ui_element_system_init(ele);
    }
  }

  ui->lua_ui_init_callback = grid_lua_ui_init;
}

void grid_module_en16_ui_init(struct grid_ain_model* ain, struct grid_led_model* led, struct grid_ui_model* ui) {

  grid_led_init(&grid_led_state, 16, NULL);
  grid_led_lookup_alloc_identity(led, 0, 16);

  grid_ui_model_init(ui, 16 + 1); // +1 for the system element

  for (uint8_t j = 0; j < 16 + 1; j++) {

    struct grid_ui_element* ele = grid_ui_element_model_init(ui, j);

    if (j < 16) {

      grid_ui_element_encoder_init(ele);
    } else {

      grid_ui_element_system_init(ele);
    }
  }

  ui->lua_ui_init_callback = grid_lua_ui_init;
}

void grid_module_octv_ui_init(struct grid_ain_model* ain, struct grid_led_model* led, struct grid_ui_model* ui) {

  // 13 ADC channels for pressure-sensitive buttons (elements 8-20), depth of 4 for smoothing
  grid_ain_init(ain, 13, 4);

  // 21 LEDs: 8 for encoders + 13 for buttons
  grid_led_init(led, 21, NULL);
  grid_led_lookup_alloc_identity(led, 0, 21);

  // 22 elements: 8 encoders + 13 buttons + 1 system
  grid_ui_model_init(ui, 21 + 1);

  for (uint8_t j = 0; j < 21 + 1; j++) {

    struct grid_ui_element* ele = grid_ui_element_model_init(ui, j);

    if (j < 8) {
      // Elements 0-7: Encoders (with push buttons integrated)
      grid_ui_element_encoder_init(ele);

    } else if (j < 21) {
      // Elements 8-20: Pressure-sensitive buttons
      grid_ui_element_button_init(ele);

    } else {
      // Element 21: System element
      grid_ui_element_system_init(ele);
    }
  }

  ui->lua_ui_init_callback = grid_lua_ui_init;
}

void grid_ui_element_lcd_template_parameter_init_vsn_left(struct grid_ui_template_buffer* buf) {

  grid_ui_element_lcd_template_parameter_init(buf);

  int32_t* template_parameter_list = buf->template_parameter_list;

  template_parameter_list[GRID_LUA_FNC_L_SCREEN_INDEX_index] = 0;
  template_parameter_list[GRID_LUA_FNC_L_SCREEN_WIDTH_index] = 320;
  template_parameter_list[GRID_LUA_FNC_L_SCREEN_HEIGHT_index] = 240;
}

void grid_module_vsnl_ui_init(struct grid_ain_model* ain, struct grid_led_model* led, struct grid_ui_model* ui) {

  grid_ain_init(ain, 16, 4);        // TODO: 12 ain for TEK2
  grid_led_init(led, 13 + 5, NULL); // TODO: 18 led for TEK2

  for (uint8_t i = 0; i < 8; ++i) {
    grid_led_lookup_alloc_single(led, i, i + 10);
  }
  grid_led_lookup_alloc_multi(led, 8, 5, (uint8_t[5]){5, 6, 7, 8, 9});

  grid_ui_model_init(ui, 14 + 1);

  for (uint8_t j = 0; j < 14 + 1; j++) {

    struct grid_ui_element* ele = grid_ui_element_model_init(ui, j);

    if (j < 8) {

      grid_ui_element_button_init(ele);

    } else if (j < 9) {

      grid_ui_element_endless_init(ele);

    } else if (j < 13) {

      grid_ui_element_button_init(ele);

    } else if (j < 14) {

      grid_ui_element_lcd_init(ele, grid_ui_element_lcd_template_parameter_init_vsn_left);
    } else {
      grid_ui_element_system_init(ele);
    }
  }

  ui->lua_ui_init_callback = grid_lua_ui_init;
}

void grid_ui_element_lcd_template_parameter_init_vsn_right(struct grid_ui_template_buffer* buf) {

  grid_ui_element_lcd_template_parameter_init(buf);

  int32_t* template_parameter_list = buf->template_parameter_list;

  template_parameter_list[GRID_LUA_FNC_L_SCREEN_INDEX_index] = 1;
  template_parameter_list[GRID_LUA_FNC_L_SCREEN_WIDTH_index] = 320;
  template_parameter_list[GRID_LUA_FNC_L_SCREEN_HEIGHT_index] = 240;
}

void grid_module_vsnr_ui_init(struct grid_ain_model* ain, struct grid_led_model* led, struct grid_ui_model* ui) {

  grid_ain_init(ain, 16, 4);        // TODO: 12 ain for TEK2
  grid_led_init(led, 13 + 5, NULL); // TODO: 18 led for TEK2

  for (uint8_t i = 0; i < 8; ++i) {
    grid_led_lookup_alloc_single(led, i, i + 10);
  }
  grid_led_lookup_alloc_multi(led, 8, 5, (uint8_t[5]){0, 1, 2, 3, 4});

  grid_ui_model_init(ui, 14 + 1);

  for (uint8_t j = 0; j < 14 + 1; j++) {

    struct grid_ui_element* ele = grid_ui_element_model_init(ui, j);

    if (j < 8) {

      grid_ui_element_button_init(ele);

    } else if (j < 9) {

      grid_ui_element_endless_init(ele);

    } else if (j < 13) {

      grid_ui_element_button_init(ele);

    } else if (j < 14) {

      grid_ui_element_lcd_init(ele, grid_ui_element_lcd_template_parameter_init_vsn_right);
    } else {
      grid_ui_element_system_init(ele);
    }
  }

  ui->lua_ui_init_callback = grid_lua_ui_init;
}

void grid_module_vsn2_ui_init(struct grid_ain_model* ain, struct grid_led_model* led, struct grid_ui_model* ui) {

  grid_ain_init(ain, 16, 4);        // TODO: 12 ain for TEK2
  grid_led_init(led, 13 + 5, NULL); // TODO: 18 led for TEK2

  for (uint8_t i = 0; i < 8; ++i) {
    grid_led_lookup_alloc_single(led, i, i + 10);
  }

  grid_ui_model_init(ui, 18 + 1);

  for (uint8_t j = 0; j < 18 + 1; j++) {

    struct grid_ui_element* ele = grid_ui_element_model_init(ui, j);

    if (j < 8) {

      grid_ui_element_button_init(ele);

    } else if (j < 12) {

      grid_ui_element_button_init(ele);

    } else if (j < 13) {

      grid_ui_element_lcd_init(ele, grid_ui_element_lcd_template_parameter_init_vsn_left);
    } else if (j < 17) {

      grid_ui_element_button_init(ele);

    } else if (j < 18) {

      grid_ui_element_lcd_init(ele, grid_ui_element_lcd_template_parameter_init_vsn_right);
    } else {
      grid_ui_element_system_init(ele);
    }
  }

  ui->lua_ui_init_callback = grid_lua_ui_init;
}

void grid_module_tek2_ui_init(struct grid_ain_model* ain, struct grid_led_model* led, struct grid_ui_model* ui) {

  grid_ain_init(ain, 16, 4);        // TODO: 12 ain for TEK2
  grid_led_init(led, 13 + 5, NULL); // TODO: 18 led for TEK2

  for (uint8_t i = 0; i < 8; ++i) {
    grid_led_lookup_alloc_single(led, i, i + 10);
  }
  grid_led_lookup_alloc_multi(led, 8, 5, (uint8_t[5]){0, 1, 2, 3, 4});
  grid_led_lookup_alloc_multi(led, 9, 5, (uint8_t[5]){5, 6, 7, 8, 9});

  grid_ui_model_init(ui, 10 + 1);

  for (uint8_t j = 0; j < 10 + 1; j++) {

    struct grid_ui_element* ele = grid_ui_element_model_init(ui, j);

    if (j < 8) {

      grid_ui_element_button_init(ele);

    } else if (j < 10) {

      grid_ui_element_endless_init(ele);

    } else {
      grid_ui_element_system_init(ele);
    }
  }

  ui->lua_ui_init_callback = grid_lua_ui_init;
}

bool grid_module_zona_led_is_alert_all(uint8_t n) {

  uint8_t x = n % 9;
  uint8_t y = (9 - 1) - n / 9;

  return x == 0 || x == 9 - 1 || y == 0 || y == 9 - 1;
}

#define R0 8, 7, 6, 5, 4, 3, 2, 1, 0
#define R1 9, 10, 11, 12, 13, 14, 15, 16, 17
#define R2 26, 25, 24, 23, 22, 21, 20, 19, 18
#define R3 27, 28, 29, 30, 31, 32, 33, 34, 35
#define R4 44, 43, 42, 41, 40, 39, 38, 37, 36
#define R5 45, 46, 47, 48, 49, 50, 51, 52, 53
#define R6 62, 61, 60, 59, 58, 57, 56, 55, 54
#define R7 63, 64, 65, 66, 67, 68, 69, 70, 71
#define R8 80, 79, 78, 77, 76, 75, 74, 73, 72

void grid_module_zona_ui_init(struct grid_ain_model* ain, struct grid_led_model* led, struct grid_ui_model* ui) {

  grid_ain_init(ain, 5, 4);
  grid_led_init(led, 81, grid_module_zona_led_is_alert_all);
  grid_led_lookup_alloc_multi(led, 0, 81, (uint8_t[81]){R0, R1, R2, R3, R4, R5, R6, R7, R8});

  grid_ui_model_init(ui, 2);

  grid_ui_element_touch_init(grid_ui_element_model_init(ui, 0));
  grid_ui_element_system_init(grid_ui_element_model_init(ui, 1));

  ui->lua_ui_init_callback = grid_lua_ui_init;
}

typedef int (*lua_api_t)(lua_State* L);

static const lua_api_t getters[GRID_PARAMETER_ELEMENT_COUNT] = {
    [GRID_PARAMETER_ELEMENT_TOUCH] = touch_get,
};

static const lua_api_t setters[GRID_PARAMETER_ELEMENT_COUNT] = {
    [GRID_PARAMETER_ELEMENT_TOUCH] = touch_set,
};

static int getset(lua_State* L, const lua_api_t* funs) {

  struct grid_ui_element* ele = grid_ui_lua_element_address(L, 1);
  assert(ele && ele->type < GRID_PARAMETER_ELEMENT_COUNT);
  lua_api_t fun = funs[ele->type];

  if (!fun) {
    luaL_error(L, "element type has no getter/setter");
  }

  return fun(L);
}

GRID_LUA_FNC_GSV_DEFI(0)
GRID_LUA_FNC_GSV_DEFI(1)
GRID_LUA_FNC_GSV_DEFI(2)
GRID_LUA_FNC_GSV_DEFI(3)
GRID_LUA_FNC_GSV_DEFI(4)
GRID_LUA_FNC_GSV_DEFI(5)
GRID_LUA_FNC_GSV_DEFI(6)
GRID_LUA_FNC_GSV_DEFI(7)
GRID_LUA_FNC_GSV_DEFI(8)
GRID_LUA_FNC_GSV_DEFI(9)
GRID_LUA_FNC_GSV_DEFI(10)
GRID_LUA_FNC_GSV_DEFI(11)
GRID_LUA_FNC_GSV_DEFI(12)
GRID_LUA_FNC_GSV_DEFI(13)
GRID_LUA_FNC_GSV_DEFI(14)
GRID_LUA_FNC_GSV_DEFI(15)
GRID_LUA_FNC_GSV_DEFI(16)
GRID_LUA_FNC_GSV_DEFI(17)
GRID_LUA_FNC_GSV_DEFI(18)
GRID_LUA_FNC_GSV_DEFI(19)
GRID_LUA_FNC_GSV_DEFI(20)
GRID_LUA_FNC_GSV_DEFI(21)
GRID_LUA_FNC_GSV_DEFI(22)
GRID_LUA_FNC_GSV_DEFI(23)
GRID_LUA_FNC_GSV_DEFI(24)
GRID_LUA_FNC_GSV_DEFI(25)
GRID_LUA_FNC_GSV_DEFI(26)
