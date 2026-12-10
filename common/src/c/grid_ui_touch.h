#ifndef GRID_UI_TOUCH_H
#define GRID_UI_TOUCH_H

#include <stdint.h>

#include "grid_cal.h"
#include "grid_protocol.h"
#include "grid_ui.h"

struct touchinfo_t {
  uint8_t id;
  uint8_t event;
  uint16_t x;
  uint16_t y;
  uint8_t a;
};

struct touchvalue_t {
  uint8_t id;
  uint8_t event;
  int32_t x;
  int32_t y;
  int32_t a;
};

struct gesture1info_t {
  uint8_t id;
  uint8_t event;
  uint16_t x;
  uint16_t y;
  uint8_t dir;
  uint16_t dist;
};

struct gesture2info_t {
  uint8_t pinch;
  uint8_t rotate;
  uint8_t stretch;
  uint16_t x;
  uint16_t y;
  uint8_t dir;
  uint16_t dist;
};

struct grid_ui_touch_state {
  struct grid_ui_element* parent;
  uint8_t adc_bit_depth;
  struct grid_cal_leddiv leddiv;
  int32_t prev_x[5];
  int32_t prev_y[5];
  int32_t prev_a[5];
  uint8_t prev_event[5];
  int32_t x_min;
  int32_t y_min;
  int32_t a_min;
  int32_t x_max;
  int32_t y_max;
  int32_t a_max;
  struct touchvalue_t touch_value;
  struct grid_swsr_t touch_swsr;
  struct gesture1info_t gesture1_info;
  struct grid_swsr_t gesture1_swsr;
  struct gesture2info_t gesture2_info;
  struct grid_swsr_t gesture2_swsr;
};

void grid_ui_touch_state_init(struct grid_ui_touch_state* state, uint8_t adc_bit_depth);

int touch_get(lua_State* L);
int touch_set(lua_State* L);

void grid_ui_element_touch_init(struct grid_ui_element* ele);
void grid_ui_element_touch_template_parameter_init(struct grid_ui_template_buffer* buf);

static inline struct grid_ui_touch_state* grid_ui_touch_get_state(struct grid_ui_element* ele) { return (struct grid_ui_touch_state*)ele->primary_state; }

void grid_ui_touch_store_input(struct grid_ui_touch_state* state, struct touchinfo_t info);
void grid_ui_touch_store_gesture1(struct grid_ui_touch_state* state, struct gesture1info_t info);
void grid_ui_touch_store_gesture2(struct grid_ui_touch_state* state, struct gesture2info_t info);

// clang-format off

#define GRID_LUA_T_TYPE "Touch"

extern const luaL_Reg GRID_LUA_T_INDEX_META[];

#define GRID_LUA_T_META_init \
  GRID_LUA_T_TYPE " = { __index = {" \
  \
  "type = 'touch', " \
  \
  "post_init_cb = function (self) " \
  "self:" GRID_LUA_FNC_A_INIT_short "() " \
  "end," \
  \
  GRID_LUA_FNC_ASSIGN_META_PAR1_RET("gen", GRID_LUA_FNC_G_ELEMENTNAME_short) "," \
  \
  GRID_LUA_FNC_ASSIGN_META_EVENT(INIT, TOUCH_INIT) \
  \
  "}}"

#define GRID_ACTIONSTRING_TOUCH_INIT "--[[@cb]]function laddr2to1(x,y)return glag(0,x+y*9)end for i=0,self:lwi()*self:lwi()-1 do gln(i,1,0,0,0)gld(i,1,128,128,128)glx(i,1,255,255,255)gls(i,1,1)glf(i,1,1)glp(i,1,255)end--[[@fst]]self.touch_cb=function(self,id,evt,x,y,a)--[[@cb]]local tp={(x/127)*(self:lwi()-1),(y/127)*(self:lwi()-1)}local xs={math.floor(tp[1]),math.ceil(tp[1])}local ys={math.floor(tp[2]),math.ceil(tp[2])}for i=xs[1],xs[2]do for j=ys[1],ys[2]do local d={tp[1]-i,tp[2]-j}local dist=math.sqrt(d[1]*d[1]+d[2]*d[2])if dist<1 then local pha=math.tointeger((dist*255)//1)glf(laddr2to1(i,j),1,1)glp(laddr2to1(i,j),1,pha)glt(laddr2to1(i,j),1,255-pha)end end end--[[@fen]]end--[[@fst]]self.gesture1_cb=function(self,id,evt,x,y,dir,dis)--[[@cb]]local g1n={[1]=\"press\",[2]=\"release\",[3]=\"single\",[4]=\"double\",[5]=\"flick\",[8]=\"long\",[10]=\"tapnpress\"}if g1n[evt]then print(id,g1n[evt],x,y,dir,dis)end--[[@fen]]end"

// clang-format on

#endif /* GRID_UI_TOUCH_H */
