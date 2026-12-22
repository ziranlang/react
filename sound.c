#include "../ui/components.h"

/* The react-native-sound player over the shared audio mixer. A mixer voice ends
 * with its sound, so the player itself remembers where to continue. */
static zx_value find_resource, mixer_play, mixer_sequence, mixer_stop, mixer_pause,
    mixer_resume, mixer_playing, mixer_volume, mixer_duration;

static double sound_position(zx_value sound) {
  double position = u_num(sound, "position"), duration = u_num(sound, "duration");
  if (zxv_truth(u_get(sound, "playing"))) {
    position += (zxv_now() - u_num(sound, "started")) / 1000;
  }
  if (position > duration) {
    position = zxv_truth(u_get(sound, "loops")) && duration > 0
                   ? position - floor(position / duration) * duration
                   : duration;
  }
  return position;
}

/* Stop the voice and keep POSITION for the next start. */
static void sound_halt(zx_value sound, double position) {
  zx_value voice = u_get(sound, "voice");
  if (zxv_truth(voice)) {
    zxv_call1(mixer_stop, voice);
  }
  u_number(sound, "voice", 0);
  u_number(sound, "position", position);
  u_set(sound, "playing", zxv_boolean(0));
}

static zx_value sound_finish(zx_value turn, zx_value args);

static void sound_watch(zx_value sound, zx_value voice, double seconds) {
  zxv_method1(zxv_delay(zxv_number(u_max(20, ceil(seconds * 1000)))), "then",
              zxv_bind(sound_finish, zxv_record("sound", sound, "voice", voice)));
}

static int sound_start(zx_value sound) {
  double position = sound_position(sound), duration = u_num(sound, "duration");
  if (position >= duration) {
    position = 0;
  }
  int loop = zxv_truth(u_get(sound, "loops")) && position == 0;
  zx_value options =
               zxv_record("volume", u_get(sound, "volume"), "loop", zxv_boolean(loop)),
           resource = u_get(sound, "resource");
  zx_value voice = position > 0
                       ? zxv_call2(mixer_sequence,
                                   zxv_list(zxv_record("sound", resource, "start",
                                                       zxv_number(position))),
                                   options)
                       : zxv_call2(mixer_play, resource, options);
  if (!zxv_truth(voice)) {
    return 0;
  }
  u_set(sound, "voice", voice);
  u_set(sound, "playing", zxv_boolean(1));
  u_number(sound, "position", position);
  u_number(sound, "started", zxv_now());
  if (!loop) {
    sound_watch(sound, voice, duration - position);
  }
  return 1;
}

/* A voice that was stopped or replaced since the timer began does not finish. */
static zx_value sound_finish(zx_value turn, zx_value args) {
  (void)args;
  zx_value sound = u_get(turn, "sound"), voice = u_get(turn, "voice");
  if (!zxv_equal(u_get(sound, "voice"), voice) || !zxv_truth(u_get(sound, "playing"))) {
    return zxv_undefined();
  }
  if (zxv_truth(zxv_call1(mixer_playing, voice))) {
    sound_watch(sound, voice, 0.02);
    return zxv_undefined();
  }
  zx_value ended = u_get(sound, "ended");
  sound_halt(sound, 0);
  if (zxv_truth(u_get(sound, "loops"))) {
    sound_start(sound);
  } else if (u_is_function(ended)) {
    u_set(sound, "ended", zxv_undefined());
    zxv_call1(ended, zxv_boolean(1));
  }
  return zxv_undefined();
}

static void sound_unavailable(const char *name) {
  zxv_throw(zxv_error(u_suffix(zxv_string(name), " is not supported by this player")));
}

static zx_value sound_method(zx_value binding, zx_value args) {
  zx_value sound = u_get(binding, "sound"), op = u_get(binding, "op"),
           self = u_get(sound, "self"), value = u_at(args, 0),
           voice = u_get(sound, "voice");
  int loaded = zxv_truth(u_get(sound, "loaded")),
      playing = zxv_truth(u_get(sound, "playing")), callback = u_is_function(value);
  if (u_is(op, "isLoaded") || u_is(op, "isPlaying")) {
    return zxv_boolean(u_is(op, "isLoaded") ? loaded : playing);
  }
  if (u_is(op, "play")) {
    if (loaded && !playing) {
      u_set(sound, "ended", value);
      loaded = !zxv_truth(voice);
      if (!loaded) {
        zxv_call1(mixer_resume, voice);
        u_set(sound, "playing", zxv_boolean(1));
        u_number(sound, "started", zxv_now());
        sound_watch(sound, voice, u_num(sound, "duration") - u_num(sound, "position"));
        return self;
      }
      loaded = sound_start(sound);
    }
    if (!loaded && callback) {
      zxv_call1(value, zxv_boolean(0));
    }
  } else if (u_is(op, "pause") && loaded) {
    if (playing) {
      double position = sound_position(sound);
      zxv_call1(mixer_pause, voice);
      u_number(sound, "position", position);
      u_set(sound, "playing", zxv_boolean(0));
    }
    if (callback) {
      zxv_call0(value);
    }
  } else if ((u_is(op, "stop") || u_is(op, "reset")) && loaded) {
    sound_halt(sound, 0);
    if (callback) {
      zxv_call0(value);
    }
  } else if (u_is(op, "release") && loaded) {
    sound_halt(sound, 0);
    u_set(sound, "loaded", zxv_boolean(0));
  } else if (u_is(op, "setCurrentTime") && loaded) {
    sound_halt(sound, u_max(0, u_value_number(value)));
    if (playing) {
      sound_start(sound);
    }
  } else if (u_is(op, "getCurrentTime") && loaded && callback) {
    zxv_call2(value, zxv_number(sound_position(sound)), zxv_boolean(playing));
    return zxv_undefined();
  }
  return self;
}

static zx_value sound_read(zx_value binding, zx_value args) {
  (void)args;
  return zxv_get(u_get(binding, "sound"), u_get(binding, "field"));
}

static zx_value sound_write(zx_value binding, zx_value args) {
  zx_value sound = u_get(binding, "sound"), field = u_get(binding, "field"),
           value = u_at(args, 0);
  int playing = zxv_truth(u_get(sound, "playing"));
  if (u_is(field, "volume")) {
    u_set(sound, "volume", value);
    if (zxv_truth(u_get(sound, "voice"))) {
      zxv_call2(mixer_volume, u_get(sound, "voice"), value);
    }
  } else if (u_is(field, "loops")) {
    /* A voice fixes its repetition at the start. Continue in a new one. */
    double position = sound_position(sound);
    u_set(sound, "loops", value);
    if (playing) {
      sound_halt(sound, position);
      sound_start(sound);
    }
  } else if (!zxv_equal(value, zxv_get(sound, field))) {
    sound_unavailable(u_is(field, "pan")     ? "Sound.setPan"
                      : u_is(field, "speed") ? "Sound.setSpeed"
                                             : "Sound.setPitch");
  }
  return u_get(sound, "self");
}

static zx_value sound_prepare(zx_value sound, zx_value ignored) {
  (void)ignored;
  zx_value ready = u_get(sound, "ready"), resource = u_get(sound, "resource");
  double duration = u_is_undefined(resource)
                        ? 0
                        : u_value_number(zxv_call1(mixer_duration, resource));
  if (duration > 0) {
    u_number(sound, "duration", duration);
    u_set(sound, "loaded", zxv_boolean(1));
  }
  if (!u_is_function(ready)) {
    return zxv_undefined();
  }
  return duration > 0 ? zxv_call2(ready, zxv_null(),
                                  zxv_record("duration", zxv_number(duration)))
                      : zxv_call1(ready, zxv_record("code", zxv_number(-1), "message",
                                                    zxv_string("resource not found")));
}

/* The base path and the callback are both optional. */
static zx_value sound_new(zx_value ignored, zx_value args) {
  (void)ignored;
  zx_value filename = u_at(args, 0), base = u_at(args, 1), ready = u_at(args, 2);
  if (u_is_function(base)) {
    ready = base;
  }
  zx_value path = filename;
  if (zxv_is_string(base) && u_length(base)) {
    path = zxv_concat(u_suffix(base, "/"), filename);
  }
  zx_value sound = zxv_record(
      "filename", path, "resource", zxv_call1(find_resource, path), "ready", ready,
      "volume", zxv_number(1), "pan", zxv_number(0), "speed", zxv_number(1), "pitch",
      zxv_number(1), "loops", zxv_number(0), "duration", zxv_number(-1), "channels",
      zxv_number(-1), "position", zxv_number(0));
  zx_value self = zxv_object();
  u_set(sound, "self", self);
  const char *methods[] = {"isLoaded",       "play",           "pause",
                           "stop",           "reset",          "release",
                           "getCurrentTime", "setCurrentTime", "isPlaying"};
  for (size_t i = 0; i < u_count(methods); i++) {
    zx_value op = zxv_string(methods[i]);
    zxv_set(self, op, zxv_bind(sound_method, zxv_record("sound", sound, "op", op)));
  }
  const char *getters[] = {"getFilename", "getDuration",     "getNumberOfChannels",
                           "getVolume",   "getSpeed",        "getPitch",
                           "getPan",      "getNumberOfLoops"};
  const char *fields[] = {"filename", "duration", "channels", "volume",
                          "speed",    "pitch",    "pan",      "loops"};
  for (size_t i = 0; i < u_count(getters); i++) {
    u_set(self, getters[i],
          zxv_bind(sound_read,
                   zxv_record("sound", sound, "field", zxv_string(fields[i]))));
  }
  const char *setters[] = {"setVolume", "setSpeed", "setPitch", "setPan",
                           "setNumberOfLoops"};
  const char *names[] = {"volume", "speed", "pitch", "pan", "loops"};
  for (size_t i = 0; i < u_count(setters); i++) {
    u_set(self, setters[i],
          zxv_bind(sound_write,
                   zxv_record("sound", sound, "field", zxv_string(names[i]))));
  }
  zxv_method1(zxv_delay(zxv_number(0)), "then", zxv_bind(sound_prepare, sound));
  return self;
}

/* These choose a platform audio session. The mixer has a single output, so
 * there is nothing to select. */
static zx_value sound_session(zx_value ignored, zx_value args) {
  (void)ignored;
  (void)args;
  return zxv_undefined();
}

typedef struct SoundProps {
  ZX_OPTIONAL double duration;
  ZX_OPTIONAL double numberOfChannels;
} SoundProps;

/* An annotation applies to the first declaration on its source line. */
// clang-format off
ZX_TYPE_NAME("default") typedef struct Sound {
  _Bool (*isLoaded)(void);
  struct Sound (*play)(
      ZX_OPTIONAL void (*onEnd)(_Bool successfully));
  struct Sound (*pause)(
      ZX_OPTIONAL void (*callback)(void));
  struct Sound (*stop)(
      ZX_OPTIONAL void (*callback)(void));
  struct Sound (*reset)(void);
  struct Sound (*release)(void);
  const char *(*getFilename)(void);
  double (*getDuration)(void);
  double (*getNumberOfChannels)(void);
  double (*getVolume)(void);
  double (*getSpeed)(void);
  double (*getPitch)(void);
  double (*getPan)(void);
  double (*getNumberOfLoops)(void);
  struct Sound (*setVolume)(double value);
  struct Sound (*setPan)(double value);
  struct Sound (*setNumberOfLoops)(double value);
  struct Sound (*setSpeed)(double value);
  struct Sound (*setPitch)(double value);
  void (*getCurrentTime)(void (*callback)(double seconds, _Bool isPlaying));
  struct Sound (*setCurrentTime)(double value);
  _Bool (*isPlaying)(void);
} Sound;

typedef union SoundBase {
  const char *path;
  void (*ready)(zx_value error, SoundProps props);
} SoundBase;

typedef struct SoundClass {
  ZX_NAME("new") Sound (*create)(const char *filename,
      ZX_OPTIONAL SoundBase basePath,
      ZX_OPTIONAL void (*onError)(zx_value error, SoundProps props),
      ZX_OPTIONAL zx_value options);
  void (*setCategory)(const char *value,
      ZX_OPTIONAL _Bool mixWithOthers);
  void (*enableInSilenceMode)(_Bool enabled);
  void (*setActive)(_Bool active);
  void (*setMode)(const char *value);
  void (*enable)(_Bool enabled);
  void (*setSpeakerPhone)(_Bool enabled);
  const char *MAIN_BUNDLE;
  const char *DOCUMENT;
  const char *LIBRARY;
  const char *CACHES;
} SoundClass;

ZX_NAME("default") extern const SoundClass sound_class;
// clang-format on

static void zx_module_init(void) {
  zxv_declared_public();
  find_resource = zxv_import("./native.c", "react_resource");
  mixer_play = zxv_import("ziran/audio/audio", "play");
  mixer_sequence = zxv_import("ziran/audio/audio", "playSequence");
  mixer_stop = zxv_import("ziran/audio/audio", "stop");
  mixer_pause = zxv_import("ziran/audio/audio", "pause");
  mixer_resume = zxv_import("ziran/audio/audio", "resume");
  mixer_playing = zxv_import("ziran/audio/audio", "isPlaying");
  mixer_volume = zxv_import("ziran/audio/audio", "setVolume");
  mixer_duration = zxv_import("ziran/audio/audio", "duration");
  zx_value sound = zxv_bind(sound_new, zxv_null());
  const char *session[] = {"setCategory", "enableInSilenceMode", "setActive", "setMode",
                           "enable",      "setSpeakerPhone"};
  for (size_t i = 0; i < u_count(session); i++) {
    u_set(sound, session[i], zxv_bind(sound_session, zxv_null()));
  }
  const char *folders[] = {"MAIN_BUNDLE", "DOCUMENT", "LIBRARY", "CACHES"};
  for (size_t i = 0; i < u_count(folders); i++) {
    u_set(sound, folders[i], zxv_string(""));
  }
  zxv_export("default", sound);
}
