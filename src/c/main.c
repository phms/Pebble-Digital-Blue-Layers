#include <pebble.h>

// Digital Blue Layers: a rebuild of the 2016 watchface for all 7 platforms.
// Blue "layers" wallpaper, big time and date, and a Bluetooth icon plus a buzz
// when the phone disconnects. The clock rises above a Timeline Quick View peek.
// Ticks once a minute (MINUTE_UNIT) to save battery.

static Window *s_window;
static BitmapLayer *s_bg_layer;
static GBitmap *s_bg_bitmap;
#ifdef PBL_BW
static Layer *s_panel_layer;     // B&W legibility panel behind the text
#endif
static Layer *s_overlay_layer;   // BT disconnect indicator
static TextLayer *s_time_shadow, *s_time_layer;
static TextLayer *s_date_shadow, *s_date_layer;

static char s_time_buf[8];
static char s_date_buf[16];
static bool s_bt_connected = true;
static bool s_bt_alerted = false;   // disconnected long enough to show icon + buzz
static int s_time_rest_y;   // clock frame y at rest (nothing obstructing)

// Wait this long, still disconnected, before alerting — swallows the brief
// dropouts (walking away from the phone, pocket, etc.) that aren't real.
#define BT_ALERT_DELAY_MS 60000
static AppTimer *s_bt_timer;   // pending disconnect-alert timer, or NULL

// Draw a classic Bluetooth rune in a w x h box whose top-left is `o`, in `color`.
// The rune is defined on a 2:3 grid; w/h let it scale per platform.
static void draw_bt_glyph(GContext *ctx, GPoint o, GColor color, int w, int h) {
  const int cx = w / 2, x0 = 0, x1 = w;   // spine x, left/right wing x
  const int y0 = 0, y1 = h, q1 = h / 4, q3 = 3 * h / 4;
  graphics_context_set_stroke_color(ctx, color);
  graphics_context_set_stroke_width(ctx, 1);
  // vertical spine
  graphics_draw_line(ctx, GPoint(o.x + cx, o.y + y0), GPoint(o.x + cx, o.y + y1));
  // upper "wings"
  graphics_draw_line(ctx, GPoint(o.x + cx, o.y + y0), GPoint(o.x + x1, o.y + q1));
  graphics_draw_line(ctx, GPoint(o.x + x1, o.y + q1), GPoint(o.x + x0, o.y + q3));
  // lower "wings"
  graphics_draw_line(ctx, GPoint(o.x + cx, o.y + y1), GPoint(o.x + x1, o.y + q3));
  graphics_draw_line(ctx, GPoint(o.x + x1, o.y + q3), GPoint(o.x + x0, o.y + q1));
}

#ifdef PBL_BW
// On 1-bit screens the dithered art would swallow white text, so the original
// painted a solid black panel behind the clock. Color screens don't need it.
static void panel_update_proc(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  graphics_context_set_fill_color(ctx, GColorBlack);
  // Equal left/right margins, running down to the bottom edge (2016 classic look).
  const int margin = 8;
  graphics_fill_rect(ctx, GRect(margin, b.size.h - 64, b.size.w - 2 * margin, 64),
                     0, GCornerNone);
}
#endif

static void overlay_update_proc(Layer *layer, GContext *ctx) {
  // Bluetooth: show the rune only once the disconnect has lasted long enough
  // (the debounce), not on every momentary drop.
  if (!s_bt_alerted) return;
  GRect b = layer_get_bounds(layer);

  // Glyph size: a touch bigger on the large emery screen.
  int gw = 8, gh = 12;
#if defined(PBL_PLATFORM_EMERY)
  gw = 11; gh = 16;
#endif

  GPoint o;
#if defined(PBL_ROUND)
  // Round (chalk/gabbro): centered at the top.
  o = GPoint(b.size.w / 2 - gw / 2, b.size.h / 12);
#else
  // Rectangular: top-right, inset by the same margin as the clock (top inset
  // mirrors the clock's bottom margin, which equals the left margin).
  int side = (13 * b.size.w + 72) / 144;
  o = GPoint(b.size.w - side - gw, side);
#endif

#ifdef PBL_BW
  // The dithered B&W art swallows a thin white rune, so seat it in a solid
  // black disc (white glyph inside a black circle) for legibility.
  GPoint c = GPoint(o.x + gw / 2, o.y + gh / 2);
  int r = (gh > gw ? gh : gw) / 2 + 3;
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_circle(ctx, c, r);
#endif
  draw_bt_glyph(ctx, o, GColorWhite, gw, gh);
}

// Keep the clock visible above a Timeline Quick View peek: sit ONLY the time
// just a few pixels above the top of the peek (never lower than its rest spot).
// The date stays put: the peek may cover it on rectangular screens (intended),
// and it is hidden on round ones (see below).
static void reposition_time(void) {
  Layer *root = window_get_root_layer(s_window);
  GRect un = layer_get_unobstructed_bounds(root);

  Layer *tl = text_layer_get_layer(s_time_layer);
  Layer *sl = text_layer_get_layer(s_time_shadow);
  GRect tf = layer_get_frame(tl);

  const int gap = 2;   // pixels between the clock frame and the top of the peek
  int y = s_time_rest_y;
  int desired = un.origin.y + un.size.h - gap - tf.size.h;
  if (desired < y) y = desired;   // only lift, never push it lower than rest
  if (y < 0) y = 0;
  tf.origin.y = y;                      layer_set_frame(tl, tf);
  GRect sf = layer_get_frame(sl);  sf.origin.y = y + 1;  layer_set_frame(sl, sf);

#if defined(PBL_BW) || defined(PBL_ROUND)
  bool obstructed = un.size.h < layer_get_bounds(root).size.h;
#endif
#ifdef PBL_BW
  // Hide the black legibility panel while a notification/peek is showing.
  layer_set_hidden(s_panel_layer, obstructed);
#endif
#ifdef PBL_ROUND
  // Round: hide the date during a peek — it would otherwise poke out below the
  // banner on the curved bottom.
  layer_set_hidden(text_layer_get_layer(s_date_layer), obstructed);
  layer_set_hidden(text_layer_get_layer(s_date_shadow), obstructed);
#endif
}

// Unused on platforms where unobstructed_area_service_subscribe is a no-op
// (e.g. aplite), so mark it accordingly to keep the build warning-free.
static void unobstructed_change(AnimationProgress progress, void *context)
    __attribute__((unused));
static void unobstructed_change(AnimationProgress progress, void *context) {
  reposition_time();
}

static void update_time(void) {
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  strftime(s_time_buf, sizeof(s_time_buf),
           clock_is_24h_style() ? "%H:%M" : "%I:%M", t);
  strftime(s_date_buf, sizeof(s_date_buf), "%a %e %b", t);
  text_layer_set_text(s_time_layer, s_time_buf);
  text_layer_set_text(s_time_shadow, s_time_buf);
  text_layer_set_text(s_date_layer, s_date_buf);
  text_layer_set_text(s_date_shadow, s_date_buf);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  update_time();
}

// Fires BT_ALERT_DELAY_MS after a disconnect. Alert (show icon + buzz) only if
// we're STILL disconnected — a reconnect meanwhile cancels this timer, so
// momentary drops stay silent and iconless.
static void bt_alert_timeout(void *data) {
  s_bt_timer = NULL;
  if (!s_bt_connected) {
    s_bt_alerted = true;
    layer_mark_dirty(s_overlay_layer);   // icon appears now, together with...
    vibes_double_pulse();                 // ...the buzz
  }
}

static void bt_handler(bool connected) {
  bool was = s_bt_connected;
  s_bt_connected = connected;
  if (was && !connected) {
    // Just dropped: arm the delayed alert (replace any stale timer defensively).
    // Nothing shows yet — icon and buzz both wait for the timeout.
    if (s_bt_timer) app_timer_cancel(s_bt_timer);
    s_bt_timer = app_timer_register(BT_ALERT_DELAY_MS, bt_alert_timeout, NULL);
  } else if (!was && connected) {
    // Reconnected: cancel a pending alert and clear the icon if it was showing.
    if (s_bt_timer) { app_timer_cancel(s_bt_timer); s_bt_timer = NULL; }
    if (s_bt_alerted) { s_bt_alerted = false; layer_mark_dirty(s_overlay_layer); }
  }
}

// Helper: configure a text layer (transparent bg, given color/font/alignment).
static TextLayer *make_text(GRect frame, GColor color, const char *font_key,
                            GTextAlignment align) {
  TextLayer *tl = text_layer_create(frame);
  text_layer_set_background_color(tl, GColorClear);
  text_layer_set_text_color(tl, color);
  text_layer_set_font(tl, fonts_get_system_font(font_key));
  text_layer_set_text_alignment(tl, align);
  return tl;
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

  s_bg_bitmap = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_BACKGROUND);
  s_bg_layer = bitmap_layer_create(bounds);
  bitmap_layer_set_bitmap(s_bg_layer, s_bg_bitmap);
  bitmap_layer_set_compositing_mode(s_bg_layer, GCompOpSet);
  layer_add_child(root, bitmap_layer_get_layer(s_bg_layer));

#ifdef PBL_BW
  s_panel_layer = layer_create(bounds);
  layer_set_update_proc(s_panel_layer, panel_update_proc);
  layer_add_child(root, s_panel_layer);
#endif

  // Layout differs by screen type:
  //  - color rectangular (basalt/emery): clock left-aligned, no panel (2016 look)
  //  - B&W rectangular (aplite/diorite/flint): clock centered inside a centered panel
  //  - round (chalk/gabbro): clock centered, lifted off the clipped bottom
  // emery/gabbro (the largest screens) use one notch-bigger native fonts.
#if defined(PBL_PLATFORM_EMERY) || defined(PBL_PLATFORM_GABBRO)
  const char *time_font = FONT_KEY_LECO_60_NUMBERS_AM_PM;
  const char *date_font = FONT_KEY_GOTHIC_18_BOLD;
  const int time_h = 68, date_h = 24;
#else
  const char *time_font = FONT_KEY_LECO_42_NUMBERS;
  const char *date_font = FONT_KEY_GOTHIC_14_BOLD;
  const int time_h = 48, date_h = 18;
#endif

#if defined(PBL_ROUND)
  GTextAlignment align = GTextAlignmentCenter;
  int left = 0, date_left = 0, width = bounds.size.w;
#if defined(PBL_PLATFORM_GABBRO)
  int time_y = bounds.size.h - 118;   // LECO_60 sits higher than LECO_42
  int date_y = bounds.size.h - 56;
#else
  int time_y = bounds.size.h - 84;
  int date_y = bounds.size.h - 36;
#endif
#elif defined(PBL_BW)
  GTextAlignment align = GTextAlignmentCenter;
  int left = 0, date_left = 0, width = bounds.size.w;
  int time_y = bounds.size.h - 66;
  int date_y = bounds.size.h - 22;
#else
  // Color rectangular (basalt/emery). Match the 2016 basalt layout and scale
  // its side margin to the screen (13px on 144). The bottom margin uses the
  // same size as the left margin so the clock is inset equally.
  // Glyph metrics: frame-y -> visual offsets are +41 (LECO_42 bottom),
  // +5/+15 (GOTHIC_14); left side bearings are 3 (LECO) and 1 (GOTHIC).
  GTextAlignment align = GTextAlignmentLeft;
  int side   = (13 * bounds.size.w + 72) / 144;   // ~13 basalt / 18 emery
  int bottom = side;                               // bottom margin == left margin
#if defined(PBL_PLATFORM_EMERY)
  int left = side - 4, date_left = side - 1, width = bounds.size.w - side - 4;
  int date_y = bounds.size.h - bottom - 22;        // GOTHIC_18 bottom offset
  int time_y = date_y - 60;                         // gap + LECO_60 height
#else
  int left = side - 3, date_left = side - 1, width = bounds.size.w - side - 4;
  int date_y = bounds.size.h - bottom - 16;        // GOTHIC bottom offset (+1 to land the baseline)
  int time_y = date_y - 45;                         // date top(+5) - 9px gap - LECO bottom(41)
#endif
#endif

  GRect time_f = GRect(left, time_y, width, time_h);
  GRect date_f = GRect(date_left, date_y, width, date_h);

  // Shadow layers sit 1px down-right, in black, for legibility over the art.
  s_time_shadow = make_text(GRect(time_f.origin.x + 1, time_f.origin.y + 1,
                                  time_f.size.w, time_f.size.h),
                            GColorBlack, time_font, align);
  s_time_layer  = make_text(time_f, GColorWhite, time_font, align);
  s_date_shadow = make_text(GRect(date_f.origin.x + 1, date_f.origin.y + 1,
                                  date_f.size.w, date_f.size.h),
                            GColorBlack, date_font, align);
  s_date_layer  = make_text(date_f, GColorWhite, date_font, align);

  layer_add_child(root, text_layer_get_layer(s_time_shadow));
  layer_add_child(root, text_layer_get_layer(s_time_layer));
  layer_add_child(root, text_layer_get_layer(s_date_shadow));
  layer_add_child(root, text_layer_get_layer(s_date_layer));

  s_overlay_layer = layer_create(bounds);
  layer_set_update_proc(s_overlay_layer, overlay_update_proc);
  layer_add_child(root, s_overlay_layer);

  s_time_rest_y = time_f.origin.y;
  unobstructed_area_service_subscribe(
      (UnobstructedAreaHandlers){ .change = unobstructed_change }, NULL);
  reposition_time();   // honor any peek already showing at load

  update_time();
}

static void window_unload(Window *window) {
  unobstructed_area_service_unsubscribe();
  text_layer_destroy(s_time_layer);
  text_layer_destroy(s_time_shadow);
  text_layer_destroy(s_date_layer);
  text_layer_destroy(s_date_shadow);
  layer_destroy(s_overlay_layer);
#ifdef PBL_BW
  layer_destroy(s_panel_layer);
#endif
  bitmap_layer_destroy(s_bg_layer);
  gbitmap_destroy(s_bg_bitmap);
}

static void init(void) {
  s_bt_connected = connection_service_peek_pebble_app_connection();
  // If we launch already disconnected, reflect it right away (no buzz): this is
  // a standing state, not a fresh momentary drop, so the debounce doesn't apply.
  s_bt_alerted = !s_bt_connected;

  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  connection_service_subscribe((ConnectionHandlers) {
    .pebble_app_connection_handler = bt_handler,
  });
}

static void deinit(void) {
  if (s_bt_timer) app_timer_cancel(s_bt_timer);
  tick_timer_service_unsubscribe();
  connection_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
