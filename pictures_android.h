/* Addresses of pictures on Android: http, https, content, file and android.resource. */
#include "android.h"
#include "pictures.h"

typedef struct {
  JavaVM *vm;
  jobject reader;
  jmethodID open, total, next, close, stop;
} PictureReader;

static __thread JNIEnv *attached;

static JNIEnv *worker_env(PictureReader *reader) {
  if (!attached && (*reader->vm)->AttachCurrentThread(reader->vm, &attached, NULL)) {
    attached = NULL;
  }
  return attached;
}

void picture_worker_ends(void *host) {
  PictureReader *reader = host;
  if (attached) {
    (*reader->vm)->DetachCurrentThread(reader->vm);
    attached = NULL;
  }
}

/* Whether Java failed; its message becomes the picture's problem. */
static int java_failed(JNIEnv *env, PictureJob *job) {
  jthrowable error = (*env)->ExceptionOccurred(env);
  if (!error) {
    return 0;
  }
  (*env)->ExceptionClear(env);
  if (!job->problem[0]) {
    jclass type = (*env)->GetObjectClass(env, error);
    jmethodID message =
        (*env)->GetMethodID(env, type, "toString", "()Ljava/lang/String;");
    jstring words = message ? (*env)->CallObjectMethod(env, error, message) : NULL;
    const char *text = words && !(*env)->ExceptionCheck(env)
                           ? (*env)->GetStringUTFChars(env, words, NULL)
                           : NULL;
    if (text) {
      size_t length = strlen(text);
      /* Never cut a character in two. */
      while (length >= sizeof job->problem ||
             ((unsigned char)text[length] & 0xc0) == 0x80) {
        length--;
      }
      memcpy(job->problem, text, length);
      job->problem[length] = 0;
      (*env)->ReleaseStringUTFChars(env, words, text);
    }
    (*env)->ExceptionClear(env);
    (*env)->DeleteLocalRef(env, words);
    (*env)->DeleteLocalRef(env, type);
  }
  (*env)->DeleteLocalRef(env, error);
  return 1;
}

/* Text for Java, whose own kind of UTF-8 has no characters of four bytes. */
static jstring java_text(JNIEnv *env, const char *text) {
  size_t length = strlen(text);
  jbyteArray bytes = (*env)->NewByteArray(env, (jsize)length);
  if (!bytes) {
    return NULL;
  }
  (*env)->SetByteArrayRegion(env, bytes, 0, (jsize)length, (const jbyte *)text);
  jclass type = (*env)->FindClass(env, "java/lang/String");
  jmethodID make = (*env)->GetMethodID(env, type, "<init>", "([BLjava/lang/String;)V");
  jstring encoding = (*env)->NewStringUTF(env, "UTF-8");
  jstring result = (*env)->NewObject(env, type, make, bytes, encoding);
  (*env)->DeleteLocalRef(env, encoding);
  (*env)->DeleteLocalRef(env, type);
  (*env)->DeleteLocalRef(env, bytes);
  return result;
}

static int read_parts(JNIEnv *env, PictureReader *reader, PictureJob *job, jint id) {
  picture_expects(
      job, (double)(*env)->CallLongMethod(env, reader->reader, reader->total, id));
  for (;;) {
    jbyteArray part = (*env)->CallObjectMethod(env, reader->reader, reader->next, id);
    if (java_failed(env, job)) {
      return 0;
    }
    if (!part) {
      return 1;
    }
    jsize length = (*env)->GetArrayLength(env, part);
    jbyte *bytes = (*env)->GetByteArrayElements(env, part, NULL);
    int wanted = bytes && picture_receive(job, bytes, (size_t)length);
    if (bytes) {
      (*env)->ReleaseByteArrayElements(env, part, bytes, JNI_ABORT);
    }
    (*env)->DeleteLocalRef(env, part);
    if (!wanted) {
      return 0;
    }
  }
}

int picture_fetch(void *host, PictureJob *job) {
  PictureReader *reader = host;
  JNIEnv *env = worker_env(reader);
  if (!env) {
    return 0;
  }
  jstring address = java_text(env, job->address),
          headers = java_text(env, job->headers);
  jint id = (*env)->CallIntMethod(env, reader->reader, reader->open, address, headers);
  int whole = !java_failed(env, job) && read_parts(env, reader, job, id);
  (*env)->DeleteLocalRef(env, address);
  (*env)->DeleteLocalRef(env, headers);
  (*env)->CallVoidMethod(env, reader->reader, reader->close, id);
  (*env)->ExceptionClear(env);
  return whole;
}

/* The app's own folder for files that the system may delete. */
static char *cache_folder(JNIEnv *env, jobject context) {
  jclass type = (*env)->GetObjectClass(env, context);
  jobject folder = (*env)->CallObjectMethod(
      env, context, (*env)->GetMethodID(env, type, "getCacheDir", "()Ljava/io/File;"));
  if ((*env)->ExceptionCheck(env) || !folder) {
    (*env)->ExceptionClear(env);
    return NULL;
  }
  jclass file = (*env)->GetObjectClass(env, folder);
  jstring path = (*env)->CallObjectMethod(
      env, folder, (*env)->GetMethodID(env, file, "getPath", "()Ljava/lang/String;"));
  const char *text = (*env)->GetStringUTFChars(env, path, NULL);
  size_t size = strlen(text) + 10;
  char *result = malloc(size);
  if (result) {
    snprintf(result, size, "%s/pictures", text);
  }
  (*env)->ReleaseStringUTFChars(env, path, text);
  return result;
}

static PictureReader *open_reader(JNIEnv *env, ZxJavaService *service) {
  PictureReader *reader = calloc(1, sizeof *reader);
  if (!reader) {
    zx_error("cannot allocate the pictures service");
  }
  reader->vm = service->vm;
  jclass type = (*env)->GetObjectClass(env, service->object);
  jmethodID get = (*env)->GetMethodID(env, type, "pictureReader",
                                      "()Lcom/ziran/modules/ReactPictures;");
  jobject object = get ? (*env)->CallObjectMethod(env, service->object, get) : NULL;
  if (!object) {
    zx_error("cannot open the pictures service");
  }
  reader->reader = (*env)->NewGlobalRef(env, object);
  type = (*env)->GetObjectClass(env, object);
  reader->open =
      (*env)->GetMethodID(env, type, "open", "(Ljava/lang/String;Ljava/lang/String;)I");
  reader->total = (*env)->GetMethodID(env, type, "total", "(I)J");
  reader->next = (*env)->GetMethodID(env, type, "next", "(I)[B");
  reader->close = (*env)->GetMethodID(env, type, "close", "(I)V");
  reader->stop = (*env)->GetMethodID(env, type, "stop", "()V");
  if (!reader->open || !reader->total || !reader->next || !reader->close ||
      !reader->stop) {
    zx_error("invalid pictures service");
  }
  return reader;
}
