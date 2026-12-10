#include "grid_ui_touch.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "grid_ain.h"
#include "grid_lua_api.h"
#include "grid_math.h"
#include "grid_platform.h"
#include "grid_ui_system.h"

GRID_LUA_FNC_ELEMENT_POP(touch_pop, struct grid_ui_touch_state, touch_swsr, touch_value)

GRID_LUA_FNC_ELEMENT_POP(gesture1_pop, struct grid_ui_touch_state, gesture1_swsr, gesture1_info)

GRID_LUA_FNC_ELEMENT_POP(gesture2_pop, struct grid_ui_touch_state, gesture2_swsr, gesture2_info)

int touch_get(lua_State* L) {

  struct grid_ui_touch_state* state = grid_ui_lua_element_address(L, 1)->primary_state;

  switch (luaL_checkinteger(L, 2)) {
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_ELEMENT_INDEX_index, state->parent->index)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_LED_INDEX_index, state->parent->index)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_LED_WIDTH_index, 9)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_TOUCH_ID_index, state->touch_value.id)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_TOUCH_EVENT_index, state->touch_value.event)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_TOUCH_X_VALUE_index, state->touch_value.x)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_TOUCH_Y_VALUE_index, state->touch_value.y)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE1_ID_index, state->gesture1_info.id)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE1_EVENT_index, state->gesture1_info.event)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE1_X_VALUE_index, state->gesture1_info.x)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE1_Y_VALUE_index, state->gesture1_info.y)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE1_DIR_index, state->gesture1_info.dir)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE1_DIST_index, state->gesture1_info.dist)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_TOUCH_A_VALUE_index, state->touch_value.a)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE2_PINCH_index, state->gesture2_info.pinch)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE2_ROTATE_index, state->gesture2_info.rotate)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE2_STRETCH_index, state->gesture2_info.stretch)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE2_X_VALUE_index, state->gesture2_info.x)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE2_Y_VALUE_index, state->gesture2_info.y)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE2_DIR_index, state->gesture2_info.dir)
    GRID_LUA_GETV_CASE(GRID_LUA_FNC_T_GESTURE2_DIST_index, state->gesture2_info.dist)
  default:
    luaL_argcheck(L, false, 2, "inaccessible");
  }

  return 1;
}

int touch_set(lua_State* L) {

  struct grid_ui_touch_state* state = grid_ui_lua_element_address(L, 1)->primary_state;

  switch (luaL_checkinteger(L, 2)) {
    GRID_LUA_SETV_CASE(GRID_LUA_FNC_T_TOUCH_X_MIN_index, state->x_min)
    GRID_LUA_SETV_CASE(GRID_LUA_FNC_T_TOUCH_Y_MIN_index, state->y_min)
    GRID_LUA_SETV_CASE(GRID_LUA_FNC_T_TOUCH_X_MAX_index, state->x_max)
    GRID_LUA_SETV_CASE(GRID_LUA_FNC_T_TOUCH_Y_MAX_index, state->y_max)
    GRID_LUA_SETV_CASE(GRID_LUA_FNC_T_TOUCH_A_MIN_index, state->a_min)
    GRID_LUA_SETV_CASE(GRID_LUA_FNC_T_TOUCH_A_MAX_index, state->a_max)
  default:
    luaL_argcheck(L, false, 2, "inaccessible");
  }

  return 0;
}

const luaL_Reg GRID_LUA_T_INDEX_META[] = {{GRID_LUA_FNC_T_ELEMENT_INDEX_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_ELEMENT_INDEX_index)},
                                          {GRID_LUA_FNC_T_LED_INDEX_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_LED_INDEX_index)},
                                          {GRID_LUA_FNC_T_LED_WIDTH_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_LED_WIDTH_index)},
                                          {GRID_LUA_FNC_T_TOUCH_X_MIN_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_TOUCH_X_MIN_index)},
                                          {GRID_LUA_FNC_T_TOUCH_Y_MIN_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_TOUCH_Y_MIN_index)},
                                          {GRID_LUA_FNC_T_TOUCH_X_MAX_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_TOUCH_X_MAX_index)},
                                          {GRID_LUA_FNC_T_TOUCH_Y_MAX_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_TOUCH_Y_MAX_index)},
                                          {GRID_LUA_FNC_T_TOUCH_ID_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_TOUCH_ID_index)},
                                          {GRID_LUA_FNC_T_TOUCH_EVENT_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_TOUCH_EVENT_index)},
                                          {GRID_LUA_FNC_T_TOUCH_X_VALUE_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_TOUCH_X_VALUE_index)},
                                          {GRID_LUA_FNC_T_TOUCH_Y_VALUE_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_TOUCH_Y_VALUE_index)},
                                          {GRID_LUA_FNC_T_GESTURE1_ID_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE1_ID_index)},
                                          {GRID_LUA_FNC_T_GESTURE1_EVENT_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE1_EVENT_index)},
                                          {GRID_LUA_FNC_T_GESTURE1_X_VALUE_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE1_X_VALUE_index)},
                                          {GRID_LUA_FNC_T_GESTURE1_Y_VALUE_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE1_Y_VALUE_index)},
                                          {GRID_LUA_FNC_T_GESTURE1_DIR_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE1_DIR_index)},
                                          {GRID_LUA_FNC_T_GESTURE1_DIST_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE1_DIST_index)},
                                          {GRID_LUA_FNC_T_TOUCH_A_MIN_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_TOUCH_A_MIN_index)},
                                          {GRID_LUA_FNC_T_TOUCH_A_MAX_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_TOUCH_A_MAX_index)},
                                          {GRID_LUA_FNC_T_TOUCH_A_VALUE_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_TOUCH_A_VALUE_index)},
                                          {GRID_LUA_FNC_T_GESTURE2_PINCH_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE2_PINCH_index)},
                                          {GRID_LUA_FNC_T_GESTURE2_ROTATE_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE2_ROTATE_index)},
                                          {GRID_LUA_FNC_T_GESTURE2_STRETCH_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE2_STRETCH_index)},
                                          {GRID_LUA_FNC_T_GESTURE2_X_VALUE_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE2_X_VALUE_index)},
                                          {GRID_LUA_FNC_T_GESTURE2_Y_VALUE_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE2_Y_VALUE_index)},
                                          {GRID_LUA_FNC_T_GESTURE2_DIR_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE2_DIR_index)},
                                          {GRID_LUA_FNC_T_GESTURE2_DIST_short, XAFTERX(GRID_LUA_FNC_GSV_NAME, GRID_LUA_FNC_T_GESTURE2_DIST_index)},
                                          {GRID_LUA_FNC_G_TIMER_START_short, XAFTERX(GRID_LUA_FNC_META_NAME, gtt)},
                                          {GRID_LUA_FNC_G_TIMER_STOP_short, XAFTERX(GRID_LUA_FNC_META_NAME, gtp)},
                                          {GRID_LUA_FNC_G_EVENT_TRIGGER_short, XAFTERX(GRID_LUA_FNC_META_NAME, get)},
                                          {GRID_LUA_FNC_G_ELEMENTNAME_SET_short, XAFTERX(GRID_LUA_FNC_META_NAME, gsen)},
                                          {GRID_LUA_FNC_G_ELEMENTNAME_GET_short, XAFTERX(GRID_LUA_FNC_META_NAME, ggen)},
                                          {"touch_pop", touch_pop},
                                          {"gesture1_pop", gesture1_pop},
                                          {"gesture2_pop", gesture2_pop},
                                          {"getv", touch_get},
                                          {"setv", touch_set},
                                          {NULL, NULL}};

void grid_ui_touch_state_alloc(struct grid_ui_touch_state* state) {

  assert(grid_swsr_malloc(&state->touch_swsr, 10 * sizeof(state->touch_value)) == 0);
  assert(grid_swsr_malloc(&state->gesture1_swsr, 4 * sizeof(state->gesture1_info)) == 0);
  assert(grid_swsr_malloc(&state->gesture2_swsr, 4 * sizeof(state->gesture2_info)) == 0);
}

void grid_ui_touch_state_reset(struct grid_ui_touch_state* state) {

  state->x_min = 0;
  state->y_min = 0;
  state->a_min = 0;
  state->x_max = 127;
  state->y_max = 127;
  state->a_max = 127;
}

void grid_ui_touch_state_init(struct grid_ui_touch_state* state, uint8_t adc_bit_depth) {

  state->adc_bit_depth = adc_bit_depth;

  grid_cal_leddiv_init(&state->leddiv, 4);
}

bool grid_ui_touch_state_any(struct grid_ui_touch_state* state) {

  bool touch_any = grid_swsr_readable(&state->touch_swsr, sizeof(state->touch_value));
  bool gesture1_any = grid_swsr_readable(&state->gesture1_swsr, sizeof(state->gesture1_info));
  bool gesture2_any = grid_swsr_readable(&state->gesture2_swsr, sizeof(state->gesture2_info));

  return touch_any || gesture1_any || gesture2_any;
}

void grid_ui_element_touch_init(struct grid_ui_element* ele) {

  ele->type = GRID_PARAMETER_ELEMENT_TOUCH;

  ele->primary_state = grid_platform_allocate_volatile(sizeof(struct grid_ui_touch_state));
  memset(ele->primary_state, 0, sizeof(struct grid_ui_touch_state));
  grid_ui_touch_state_alloc(ele->primary_state);
  ((struct grid_ui_touch_state*)ele->primary_state)->parent = ele;

  grid_ui_element_malloc_events(ele, 2);
  grid_ui_event_init(ele, 0, GRID_PARAMETER_EVENT_INIT, GRID_LUA_FNC_A_INIT_short, GRID_ACTIONSTRING_TOUCH_INIT);
  grid_ui_event_init(ele, 1, GRID_PARAMETER_EVENT_TIMER, GRID_LUA_FNC_A_TIMER_short, GRID_ACTIONSTRING_SYSTEM_TIMER);
}

static double lerp(double a, double b, double x) { return a * (1.0 - x) + (b * x); }

void grid_ui_touch_store_input(struct grid_ui_touch_state* state, struct touchinfo_t info) {

  struct grid_ui_element* ele = state->parent;

  grid_ain_add_sample(&grid_ain_state, info.id, info.a, 8, 8);

  int32_t tmin[3] = {state->x_min, state->y_min, state->a_min};
  int32_t tmax[3] = {state->x_max, state->y_max, state->a_max};
  uint8_t bits[3] = {state->adc_bit_depth, state->adc_bit_depth, 8};

  int32_t new[3] = {info.x, info.y, info.a};
  for (int i = 0; i < 3; ++i) {

    int32_t min = MIN(tmin[i], tmax[i]);
    int32_t max = MAX(tmin[i], tmax[i]);

    if (i < 2) {
      new[i] = lerp(min, max + 1, new[i] / (double)(1 << bits[i]));
    } else {
      new[i] = grid_ain_get_average_scaled(&grid_ain_state, info.id, 8, 8, min, max);
    }

    new[i] = clampi32(new[i], min, max);

    if (tmin[i] > tmax[i]) {
      new[i] = mirrori32(new[i], min, max);
    }
  }

  struct touchvalue_t value = {info.id, info.event, new[0], new[1], new[2]};

  assert(value.id < 5);

  bool delta_x = value.x != state->prev_x[value.id];
  bool delta_y = value.y != state->prev_y[value.id];
  bool delta_a = value.a != state->prev_a[value.id];
  bool delta_event = value.event != state->prev_event[value.id];

  if (delta_x || delta_y || delta_a || delta_event) {

    state->prev_x[value.id] = value.x;
    state->prev_y[value.id] = value.y;
    state->prev_a[value.id] = value.a;
    state->prev_event[value.id] = value.event;

    // TODO write state to be read by event render

    if (grid_swsr_writable(&state->touch_swsr, sizeof(state->touch_value))) {
      grid_swsr_write(&state->touch_swsr, &value, sizeof(state->touch_value));
    }
  }
}

void grid_ui_touch_store_gesture1(struct grid_ui_touch_state* state, struct gesture1info_t info) {

  if (grid_swsr_writable(&state->gesture1_swsr, sizeof(state->gesture1_info))) {
    grid_swsr_write(&state->gesture1_swsr, &info, sizeof(state->gesture1_info));
  }
}

void grid_ui_touch_store_gesture2(struct grid_ui_touch_state* state, struct gesture2info_t info) {

  if (grid_swsr_writable(&state->gesture2_swsr, sizeof(state->gesture2_info))) {
    grid_swsr_write(&state->gesture2_swsr, &info, sizeof(state->gesture2_info));
  }
}
