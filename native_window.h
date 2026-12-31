/* Which rows of a list are built, by React Native's VirtualizedList.js,
 * VirtualizeUtils.js and ListMetricsAggregator.js: the rows around the viewport, a
 * batch at a time. Rows without getItemLayout are measured where they are drawn. */

typedef struct Cells {
  double first, last;
} Cells;

static void require(int holds, const char *message) {
  if (!holds) {
    zx_value error = zxv_error(zxv_string(message));
    u_set(error, "name", zxv_string("Invariant Violation"));
    zxv_throw(error);
  }
}

static double list_option(zx_value props, const char *name, double usual) {
  zx_value value = u_read(props, name);
  return is_nothing(value) ? usual : u_value_number(value);
}

static zx_value item_id(zx_value props, zx_value item, double index) {
  zx_value extract = u_get(props, "keyExtractor");
  if (u_is_function(extract)) {
    return zxv_call2(extract, item, zxv_number(index));
  }
  zx_value key = u_is_object(item) ? u_get(item, "key") : zxv_undefined();
  if (is_nothing(key) && u_is_object(item)) {
    key = u_get(item, "id");
  }
  return is_nothing(key) ? zxv_to_string(zxv_number(index)) : key;
}

static zx_value data_item(zx_value items, zx_value getter, double index) {
  return u_is_function(getter) ? zxv_call2(getter, items, zxv_number(index))
                               : u_at(items, (size_t)index);
}

static zx_value list_item(zx_value state, double index) {
  return data_item(u_get(state, "items"), u_get(state, "getter"), index);
}

static zx_value list_key(zx_value state, zx_value item, double index) {
  return zxv_to_string(item_id(u_get(state, "props"), item, index));
}

/* A row that was measured, or that the app describes. */
static int cell_frame(zx_value state, double index, Frame *frame) {
  if (zxv_truth(u_get(state, "layout"))) {
    *frame = list_frame(u_get(state, "props"), u_get(state, "items"), index);
    return 1;
  }
  zx_value cell =
      zxv_get(u_get(state, "cells"), list_key(state, list_item(state, index), index));
  if (!u_is_object(cell) || u_num(cell, "index") != index) {
    return 0;
  }
  *frame = (Frame){u_num(cell, "offset"), u_num(cell, "length")};
  return 1;
}

static double average_length(zx_value state) {
  double measured = u_num(state, "measured");
  return measured > 0 ? u_num(state, "total") / measured : 0;
}

/* Rows that were never drawn count as average ones. */
static Frame cell_guess(zx_value state, double index) {
  Frame frame, highest;
  if (cell_frame(state, index, &frame)) {
    return frame;
  }
  double average = average_length(state), top = u_num(state, "highest");
  if (top < index && cell_frame(state, top, &highest)) {
    return (Frame){highest.offset + highest.length + average * (index - top - 1),
                   average};
  }
  return (Frame){average * index, average};
}

/* A shared boundary belongs to the preceding row. Only row zero includes
 * its starting point. */
static int edge_direction(double offset, double index, Frame frame) {
  if (index == 0 ? offset < frame.offset : offset <= frame.offset) {
    return -1;
  }
  return offset > frame.offset + frame.length;
}

/* Try the average stride, then correct for the displacement at the actual
 * row. A header or a slightly taller row often shifts the estimate by one.
 * Never accept a prediction until the app's layout confirms it. */
static void predict_edges(zx_value state, double *edges, int count, Cells *ranges,
                          double last, Frame tail) {
  double extent = tail.offset + tail.length;
  double stride = extent / (last + 1);
  if (stride <= 0) {
    return;
  }
  double previous = -1;
  Frame frame = {0};
  for (int i = 0; i < count; i++) {
    double offset = edges[i];
    if (offset > extent) {
      edges[i] = -1;
      ranges[i].last = -1;
      continue;
    }
    double index = fmin(last, fmax(0, ceil(offset / stride) - 1));
    if (index != previous) {
      frame = index == last ? tail : cell_guess(state, index);
      previous = index;
    }
    int direction = edge_direction(offset, index, frame);
    if (direction) {
      double shift = ceil((offset - frame.offset) / stride) - 1;
      index += direction > 0 ? fmax(1, shift) : fmin(-1, shift);
      if (index < 0 || index > last) {
        continue;
      }
      Frame corrected = index == last ? tail : cell_guess(state, index);
      if (edge_direction(offset, index, corrected)) {
        continue;
      }
    }
    edges[i] = index;
    ranges[i].last = -1;
  }
}

/* Search unresolved viewport and overscan edges together. Their binary
 * searches share the first few probes, even for very uneven rows. Keep
 * measurements local since the next scroll may use a different layout. */
static void locate_cells(zx_value state, double *edges, int count, const Frame *tail) {
  double last = u_num(state, "count") - 1;
  Cells ranges[4];
  for (int i = 0; i < count; i++) {
    ranges[i] = (Cells){0, last};
  }
  if (tail) {
    predict_edges(state, edges, count, ranges, last, *tail);
  }
  int searching;
  do {
    searching = 0;
    double previous = -1;
    Frame frame = {0};
    for (int i = 0; i < count; i++) {
      Cells *range = &ranges[i];
      if (range->first > range->last) {
        continue;
      }
      double middle = range->first + floor((range->last - range->first) / 2);
      if (middle != previous) {
        frame = cell_guess(state, middle);
        previous = middle;
      }
      int direction = edge_direction(edges[i], middle, frame);
      if (direction < 0) {
        range->last = middle - 1;
      } else if (direction > 0) {
        range->first = middle + 1;
      } else {
        edges[i] = middle;
        range->last = -1;
        continue;
      }
      if (range->first > range->last) {
        edges[i] = -1;
      } else {
        searching = 1;
      }
    }
  } while (searching);
}

static double cell_at(zx_value state, double offset) {
  if (u_num(state, "count") <= 0) {
    return -1;
  }
  locate_cells(state, &offset, 1, NULL);
  return offset;
}

static Cells initial_cells(zx_value state) {
  zx_value props = u_get(state, "props");
  double count = u_num(state, "count"),
         from = floor(list_option(props, "initialScrollIndex", 0)),
         first = fmax(0, fmin(count - 1, from));
  return (Cells){first,
                 fmin(count, first + list_option(props, "initialNumToRender", 10)) - 1};
}

/* Keep the same keyed rows mounted while the host adjusts its scroll offset.
 * For a pure prepend the old key moves by exactly the change in count. */
static double list_shift(zx_value state, double previous_count) {
  zx_value hold = u_read(u_get(state, "props"), "maintainVisibleContentPosition"),
           old = u_get(state, "firstVisibleItemKey");
  double count = u_num(state, "count"),
         first = u_is_object(hold) ? list_option(hold, "minIndexForVisible", 0) : 0;
  zx_value key = first >= 0 && first < count
                     ? list_key(state, list_item(state, first), first)
                     : zxv_undefined();
  u_set(state, "firstVisibleItemKey", key);
  if (!u_is_object(hold) || is_nothing(old) || is_nothing(key) || zxv_equal(old, key)) {
    return 0;
  }
  double hint = first + count - previous_count;
  if (hint >= 0 && hint < count &&
      zxv_equal(old, list_key(state, list_item(state, hint), hint))) {
    return hint - first;
  }
  for (double i = 0; i < count; i++) {
    if (zxv_equal(old, list_key(state, list_item(state, i), i))) {
      return i - first;
    }
  }
  return 0;
}

static Cells constrained(zx_value state, Cells cells) {
  double last = u_num(state, "count") - 1,
         batch = list_option(u_get(state, "props"), "maxToRenderPerBatch", 10);
  return (Cells){fmax(0, fmin(cells.first, fmax(0, last - batch))),
                 fmin(last, cells.last)};
}

/* The visible rows, then more on both sides, most in the direction of the scroll,
 * until the window is full or the batch has enough new rows. */
static Cells window_cells(zx_value state, Cells previous) {
  zx_value props = u_get(state, "props");
  double count = u_num(state, "count"), visible = u_num(state, "viewport"),
         velocity = u_num(state, "velocity"),
         batch = list_option(props, "maxToRenderPerBatch", 10),
         ahead = (list_option(props, "windowSize", 21) - 1) * visible / 2,
         begin = fmax(0, u_num(state, "offset")), end = begin + visible;
  if (count == 0) {
    return (Cells){0, -1};
  }
  Frame tail = cell_guess(state, count - 1);
  if (tail.offset < fmax(0, begin - ahead)) {
    return (Cells){fmax(0, count - 1 - batch), count - 1};
  }
  double edges[] = {fmax(0, begin - ahead), begin, end, fmax(0, end + ahead)};
  locate_cells(state, edges, 4, zxv_truth(u_get(state, "layout")) ? &tail : NULL);
  double low = edges[0], first = edges[1], last = edges[2], high = edges[3];
  low = low < 0 ? 0 : low;
  first = first < 0 ? low : first;
  high = high < 0 ? count - 1 : high;
  last = last < 0 ? fmin(high, first + batch - 1) : last;
  double shared = fmin(last, previous.last) - fmax(first, previous.first) + 1,
         added = last - first + 1 - fmax(0, shared);
  while (first > low || last < high) {
    int full = added >= batch;
    int new_first = first <= previous.first || first > previous.last;
    int new_last = last >= previous.last || last < previous.first;
    int up = first > low && (!full || !new_first);
    int down = last < high && (!full || !new_last);
    if (full && !up && !down) {
      break;
    }
    int skip_up = velocity > 1 && down && new_last,
        skip_down = velocity < -1 && up && new_first;
    if (up && !skip_up) {
      added += new_first;
      first--;
    }
    if (down && !skip_down) {
      added += new_last;
      last++;
    }
  }
  return (Cells){first, last};
}

static Cells current_cells(zx_value state) {
  return (Cells){u_num(state, "first"), u_num(state, "last")};
}

/* The last row before INDEX that sticks to the top, or -1. */
static double sticky_before(zx_value state, double index) {
  zx_value props = u_get(state, "props"), found = zxv_undefined();
  if (zxv_truth(u_get(state, "horizontal"))) {
    return -1;
  }
  if (zxv_truth(u_get(props, "stickySections"))) {
    zx_value offsets = u_get(state, "offsets");
    size_t left = 0, right = u_length(offsets) - 1;
    while (left < right) {
      size_t middle = left + (right - left) / 2;
      if (u_at_number(offsets, middle) < index) {
        left = middle + 1;
      } else {
        right = middle;
      }
    }
    return left ? u_at_number(offsets, left - 1) : -1;
  }
  double header = zxv_truth(u_get(props, "ListHeaderComponent")), best = -1;
  found = u_read(props, "stickyHeaderIndices");
  for (size_t i = 0; i < u_length(found); i++) {
    zx_value value = u_at(found, i);
    if (!zxv_is_number(value)) {
      continue;
    }
    double row = u_value_number(value) - header;
    if (row >= 0 && row < index && row > best && floor(row) == row) {
      best = row;
    }
  }
  return best;
}

/* The rows a list starts with stay, so that a jump to its start is never blank. So do
 * the rows around the focus, and the header that sticks above the first row. */
enum { MAX_REGIONS = 4 };

static int list_regions(zx_value state, Cells *regions) {
  zx_value focus = u_get(state, "focusKey");
  double count = u_num(state, "count"), visible = u_num(state, "viewport");
  Cells window = current_cells(state);
  int amount = 0;
  regions[amount++] = window;
  if (!(list_option(u_get(state, "props"), "initialScrollIndex", 0) > 0)) {
    regions[amount++] = initial_cells(state);
  }
  double at = u_num(state, "focusIndex"), header = sticky_before(state, window.first);
  if (header >= 0) {
    regions[amount++] = (Cells){header, header};
  }
  if (zxv_is_string(focus) && at < count &&
      zxv_equal(focus, list_key(state, list_item(state, at), at))) {
    Cells around = {at, at};
    for (double room = 0; around.first > 0 && room < visible;) {
      room += cell_guess(state, --around.first).length;
    }
    for (double room = 0; around.last < count - 1 && room < visible;) {
      room += cell_guess(state, ++around.last).length;
    }
    regions[amount++] = around;
  }
  /* In order, and as one where they touch. */
  int kept = 0;
  for (int i = 1; i < amount; i++) {
    for (int j = i; j && regions[j].first < regions[j - 1].first; j--) {
      Cells other = regions[j];
      regions[j] = regions[j - 1];
      regions[j - 1] = other;
    }
  }
  for (int i = 0; i < amount; i++) {
    if (regions[i].last < regions[i].first) {
      continue;
    }
    if (kept && regions[i].first <= regions[kept - 1].last + 1) {
      regions[kept - 1].last = fmax(regions[kept - 1].last, regions[i].last);
    } else {
      regions[kept++] = regions[i];
    }
  }
  return kept;
}

static int has_more(zx_value state) {
  return u_num(state, "last") < u_num(state, "count") - 1;
}

/* The rows end with the first one whose own list still grows. That list goes first. */
static Cells until_inner(zx_value state, Cells cells) {
  zx_value inner = u_get(state, "inner");
  for (size_t i = 0; i < u_length(inner); i++) {
    zx_value list = u_at(inner, i);
    double row = has_more(list) ? cell_at(state, u_num(list, "start")) : -1;
    if (row >= cells.first && row < cells.last) {
      cells.last = row;
    }
  }
  return cells;
}

static Cells next_cells(zx_value state) {
  zx_value props = u_get(state, "props");
  Cells cells = current_cells(state);
  double visible = u_num(state, "viewport"), size = u_num(state, "size"),
         count = u_num(state, "count");
  int turned_off = zxv_truth(u_get(props, "disableVirtualization"));
  if (visible <= 0 || size <= 0 || (!turned_off && zxv_truth(u_get(state, "moving")))) {
    return cells.last >= count ? constrained(state, cells) : cells;
  }
  if (turned_off) {
    double threshold = list_option(props, "onEndReachedThreshold", 2) * visible,
           left = size - visible - u_num(state, "offset"),
           more = left < threshold ? list_option(props, "maxToRenderPerBatch", 10) : 0;
    return (Cells){0, fmin(cells.last + more, count - 1)};
  }
  return until_inner(state, window_cells(state, cells));
}

/* Blank space is in sight, or will be soon: build now instead of with the batch. */
static int is_urgent(zx_value state) {
  zx_value props = u_get(state, "props");
  Cells cells = current_cells(state);
  double offset = u_num(state, "offset"), visible = u_num(state, "viewport"),
         velocity = u_num(state, "velocity"), count = u_num(state, "count");
  if (!zxv_truth(u_get(state, "layout")) && average_length(state) <= 0) {
    return 0;
  }
  if (cells.first > 0) {
    double above = offset - cell_guess(state, cells.first).offset;
    if (above < 0 ||
        (velocity < -2 &&
         above < list_option(props, "onStartReachedThreshold", 2) * visible / 2)) {
      return 1;
    }
  }
  if (cells.last >= 0 && cells.last < count - 1) {
    double below = cell_guess(state, cells.last).offset - (offset + visible);
    return below < 0 ||
           (velocity > 2 &&
            below < list_option(props, "onEndReachedThreshold", 2) * visible / 2);
  }
  return 0;
}

#include "native_viewability.h"

static void draw_list(zx_value state) {
  double tick = u_num(state, "tick") + 1;
  u_number(state, "tick", tick);
  zxv_call1(u_get(state, "dispatch"), zxv_number(tick));
}

/* Returns whether the list will be drawn with other rows. */
static int update_cells(zx_value state) {
  update_viewable(state);
  Cells before = current_cells(state), after = next_cells(state);
  if (after.first == before.first && after.last == before.last) {
    return 0;
  }
  u_number(state, "first", after.first);
  u_number(state, "last", after.last);
  draw_list(state);
  return 1;
}

/* The delay can still resolve after an urgent draw or unmount. Break its
 * reference to the list now so the old window and its data can be collected. */
static void cancel_cell_timer(zx_value state) {
  zx_value timer = u_get(state, "timer");
  if (u_is_object(timer)) {
    u_set(timer, "state", zxv_undefined());
    u_set(state, "timer", zxv_undefined());
  }
}

static zx_value cells_due(zx_value timer, zx_value args) {
  (void)args;
  zx_value state = u_get(timer, "state");
  if (u_is_object(state)) {
    u_set(state, "timer", zxv_undefined());
    if (!zxv_truth(u_get(state, "gone"))) {
      update_cells(state);
    }
  }
  return zxv_undefined();
}

static int schedule_cells(zx_value state) {
  if (!zxv_truth(u_get(state, "urgent")) && is_urgent(state)) {
    u_set(state, "urgent", zxv_boolean(1));
    cancel_cell_timer(state);
    int drawn = update_cells(state);
    u_set(state, "urgent", zxv_boolean(drawn));
    return drawn;
  }
  /* Every row asks for this once it has its place. Which rows come next is found once,
   * when the time is up. */
  if (u_is_undefined(u_get(state, "timer"))) {
    zx_value timer = zxv_record("state", state);
    u_set(state, "timer", timer);
    after_delay(list_option(u_get(state, "props"), "updateCellsBatchingPeriod", 50),
                cells_due, timer);
  }
  return 0;
}

static void edge_reached(zx_value state) {
  zx_value props = u_get(state, "props"), start = u_get(props, "onStartReached"),
           end = u_get(props, "onEndReached");
  double visible = u_num(state, "viewport"), size = u_num(state, "size"),
         above = u_num(state, "offset"), below = size - visible - above;
  if (visible <= 0 || size <= 0 || zxv_truth(u_get(state, "moving"))) {
    return;
  }
  above = above < 0.001 ? 0 : above;
  below = below < 0.001 ? 0 : below;
  zx_value near_start = u_read(props, "onStartReachedThreshold"),
           near_end = u_read(props, "onEndReachedThreshold");
  int at_start =
          above <= (is_nothing(near_start) ? 2 : u_value_number(near_start) * visible),
      at_end = below <= (is_nothing(near_end) ? 2 : u_value_number(near_end) * visible);
  Cells cells = current_cells(state);
  if (u_is_function(end) && at_end && cells.last == u_num(state, "count") - 1 &&
      size != u_num(state, "endSent")) {
    u_number(state, "endSent", size);
    zxv_call1(end, zxv_record("distanceFromEnd", zxv_number(below)));
  }
  if (u_is_function(start) && at_start && cells.first == 0 &&
      size != u_num(state, "startSent")) {
    u_number(state, "startSent", size);
    zxv_call1(start, zxv_record("distanceFromStart", zxv_number(above)));
  }
  if (!at_start) {
    u_number(state, "startSent", 0);
  }
  if (!at_end) {
    u_number(state, "endSent", 0);
  }
}

/* The host names the place of a row after every layout. */
static zx_value cell_placed(zx_value props, zx_value args) {
  zx_value state = u_get(props, "list"), place = u_at(args, 0),
           cells = u_get(state, "cells"), key = u_get(props, "cellKey"),
           cell = zxv_get(cells, key);
  int across = zxv_truth(u_get(state, "horizontal"));
  double offset = u_num(place, across ? "x" : "y"),
         length = u_num(place, across ? "width" : "height"),
         index = u_num(props, "index");
  if (u_is_object(cell) && u_num(cell, "offset") == offset &&
      u_num(cell, "length") == length && u_num(cell, "index") == index) {
    return zxv_boolean(0);
  }
  double before = u_is_object(cell) ? u_num(cell, "length") : 0;
  if (!u_is_object(cell)) {
    u_number(state, "measured", u_num(state, "measured") + 1);
  }
  u_number(state, "total", u_num(state, "total") + length - before);
  zxv_set(cells, key,
          zxv_record("index", zxv_number(index), "offset", zxv_number(offset), "length",
                     zxv_number(length)));
  u_number(state, "highest", fmax(u_num(state, "highest"), index));
  return zxv_boolean(schedule_cells(state));
}
