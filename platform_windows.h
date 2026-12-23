#include "platform/windows/network.h"
#include <windows.h>

/* 1 when apps should be dark, 0 when they should be light. */
static int system_dark(void) {
  DWORD light = 1, size = sizeof light;
  RegGetValueW(HKEY_CURRENT_USER,
               L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
               L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &light, &size);
  return !light;
}

static int display_language(WCHAR name[LOCALE_NAME_MAX_LENGTH]) {
  return LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT), name,
                          LOCALE_NAME_MAX_LENGTH, 0) > 0;
}

static int system_right_to_left(void) {
  WCHAR name[LOCALE_NAME_MAX_LENGTH];
  DWORD layout = 0;
  /* 1 is from right to left with lines from top to bottom. */
  return display_language(name) &&
         GetLocaleInfoEx(name, LOCALE_IREADINGLAYOUT | LOCALE_RETURN_NUMBER,
                         (WCHAR *)&layout, sizeof layout / sizeof(WCHAR)) &&
         layout == 1;
}

/* The language and region of the system's own texts, such as de_CH. */
static void system_language(char *name, size_t size) {
  WCHAR wide[LOCALE_NAME_MAX_LENGTH];
  if (!display_language(wide)) {
    wcscpy(wide, L"en-US");
  }
  size_t i = 0;
  for (; wide[i] && i + 1 < size; i++) {
    name[i] = wide[i] == '-' ? '_' : (char)wide[i];
  }
  name[i] = 0;
}

/* Windows.Foundation.Metadata.ApiInformation, up to the question that is asked. */
typedef struct ApiInformation {
  const struct {
    HRESULT(WINAPI *query)(struct ApiInformation *, const GUID *, void **);
    ULONG(WINAPI *add)(struct ApiInformation *);
    ULONG(WINAPI *release)(struct ApiInformation *);
    void *others[11];
    HRESULT(WINAPI *contract)(struct ApiInformation *, void *name, UINT16, BYTE *);
  } *methods;
} ApiInformation;

typedef struct {
  UINT64 space[3];
} StringHeader;

typedef HRESULT(WINAPI *RoInitializeCall)(int);
typedef void(WINAPI *RoUninitializeCall)(void);
typedef HRESULT(WINAPI *StringReferenceCall)(const WCHAR *, UINT32, StringHeader *,
                                             void **);
typedef HRESULT(WINAPI *ActivationFactoryCall)(void *, const GUID *, void **);

/* React Native for Windows gives the number of the newest group of Windows functions
   that this Windows has, Windows.Foundation.UniversalApiContract. 0 if unknown. */
static int universal_contract(void) {
  static const GUID id = {
      0x997439fe, 0xf681, 0x4a11, {0xb4, 0x16, 0xc1, 0x3a, 0x47, 0xe8, 0xba, 0x36}};
  static const WCHAR class_name[] = L"Windows.Foundation.Metadata.ApiInformation",
                     contract_name[] = L"Windows.Foundation.UniversalApiContract";
  HMODULE library = LoadLibraryExW(L"combase.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!library) {
    return 0;
  }
  RoInitializeCall initialize =
      (RoInitializeCall)(void *)GetProcAddress(library, "RoInitialize");
  RoUninitializeCall uninitialize =
      (RoUninitializeCall)(void *)GetProcAddress(library, "RoUninitialize");
  StringReferenceCall reference = (StringReferenceCall)(void *)GetProcAddress(
      library, "WindowsCreateStringReference");
  ActivationFactoryCall factory =
      (ActivationFactoryCall)(void *)GetProcAddress(library, "RoGetActivationFactory");
  if (!initialize || !uninitialize || !reference || !factory) {
    return 0;
  }
  /* Fails when the thread already uses COM in another way, which works as well. */
  int started = SUCCEEDED(initialize(0)), version = 0;
  StringHeader headers[2];
  void *type, *name;
  ApiInformation *information = NULL;
  if (SUCCEEDED(reference(class_name, sizeof class_name / sizeof(WCHAR) - 1,
                          &headers[0], &type)) &&
      SUCCEEDED(reference(contract_name, sizeof contract_name / sizeof(WCHAR) - 1,
                          &headers[1], &name)) &&
      SUCCEEDED(factory(type, &id, (void **)&information))) {
    BYTE present = 1;
    while (version < 0xffff &&
           SUCCEEDED(information->methods->contract(information, name,
                                                    (UINT16)(version + 1), &present)) &&
           present) {
      version++;
    }
    information->methods->release(information);
  }
  if (started) {
    uninitialize();
  }
  return version;
}

static int system_version(char *fields, size_t size) {
  static int version = -1;
  if (version < 0) {
    version = universal_contract();
  }
  snprintf(fields, size, "\"os\":\"windows\",\"version\":%d", version);
  return 1;
}
