
// NOTE: This requires ArduinoOTA library

#include <Blynk/BlynkUtility.h>

#if   defined(__AVR__) && (FLASHEND >= 0xFFFF)
#include "InternalStorageAVR.h"
#elif defined(ARDUINO_ARCH_STM32)
#include <InternalStorageSTM32.h>
#elif defined(ARDUINO_ARCH_RP2040) && !defined(__MBED__)
#include <InternalStorageRP2.h>
#elif defined(ARDUINO_ARCH_RENESAS_UNO)
#include <InternalStorageRenesas.h>
#elif defined(ESP8266) || defined(ESP32)
#include "InternalStorageESP.h"
#elif defined(ARDUINO_ARCH_SAMD) || defined(ARDUINO_ARCH_NRF5)
#include "InternalStorage.h"
#elif defined(BLYNK_NCP_INTERNAL_STORAGE)
#include "BlynkNcpInternalStorage.h"
#else
  #warning "Blynk.Air: OTA update not implemented for this Primary MCU"

  class InternalStorageClass {
  public:
    virtual int open(int) { return false; }
    virtual size_t write(uint8_t) { return 0; }
    virtual void close() {}
    virtual void clear() {}
    virtual void apply() {}
    virtual long maxSize() { return 0; }
  };
  static InternalStorageClass InternalStorage;
#endif

typedef enum BlynkOtaState {
  OTA_STATE_IDLE,
  OTA_STATE_PREFETCH,
  OTA_STATE_START,
  OTA_STATE_IN_PROGRESS,
  OTA_STATE_APPLY,

  OTA_STATE_QTY
} BlynkOtaState;

static struct {
  uint32_t size;
  uint32_t offset;
  uint32_t crc32;
  int      progress;
  BlynkOtaState state;
} ota_info;


bool rpc_client_otaUpdateAvailable_impl(const char* filename, uint32_t filesize, const char* fw_type, const char* fw_ver, const char* fw_build)
{
  const uint32_t maxSize = InternalStorage.maxSize();
  if (!maxSize) {
    BLYNK_LOG("OTA is not supported");
    return false;
  }

  //InternalStorage.debugPrint();

  uint32_t percentSize = ((filesize * 100) / maxSize);
  BLYNK_LOG("OTA update: %s size: %lu (%lu%%), type: %s, version: %s, build: %s",
      filename, (unsigned long)filesize, (unsigned long)percentSize, fw_type, fw_ver, fw_build);

  if (filesize == 0 || filesize > maxSize) {
    BLYNK_LOG("File size is invalid");
    return false;
  }

  // Prepare for OTA update
  if (InternalStorage.open(filesize)) {
    BLYNK_LOG("Starting OTA");
    ota_info.size   = filesize;
    ota_info.offset = 0;
    ota_info.crc32  = 0;
    ota_info.progress = 0;

#if defined(BLYNK_NCP_OTA_PREFETCH)
    ota_info.state = OTA_STATE_PREFETCH;
#else
    ota_info.state = OTA_STATE_START;
#endif
    return true;
  } else {
    BLYNK_LOG("Starting OTA failed");
  }

  return false;
}

bool rpc_client_otaUpdateWrite_impl(uint32_t offset, rpc_buffer_t chunk, uint32_t crc32)
{
  if (ota_info.state != OTA_STATE_IN_PROGRESS) {
    BLYNK_LOG("OTA not started");
    return false;
  }

  bool crcOK = (BlynkCRC32(chunk.data, chunk.length) == crc32);

#if defined(BLYNK_DEBUG_ALL)
  BLYNK_LOG("OTA chunk @% 6lx, size: %u, crc: %08lx => %s",
      (unsigned long)offset, (unsigned)chunk.length, (unsigned long)crc32, crcOK ? "OK" : "fail!");
#endif

  if (!crcOK) { return false; }
  if (ota_info.offset != offset) {
    BLYNK_LOG("Offset mismatch");
    return false;
  }
  if (chunk.length > ota_info.size - ota_info.offset) {
    BLYNK_LOG("Chunk exceeds file size");
    return false;
  }

  // Store the update
  const uint8_t* data = chunk.data;
  for (unsigned i = 0; i < chunk.length; i++) {
    if (InternalStorage.write(data[i]) == false) {
      return false;
    }
  }

  // Compute cumulative CRC32
  ota_info.crc32  = BlynkCRC32(chunk.data, chunk.length, ota_info.crc32);
  ota_info.offset += chunk.length;

#ifdef BLYNK_PRINT
  const int progress = (ota_info.offset*100)/ota_info.size;
  if (progress - ota_info.progress >= 5 || progress == 100) {
    ota_info.progress = progress;
    BLYNK_PRINT.print("\rUpdating MCU... ");
    BLYNK_PRINT.print(progress);
    BLYNK_PRINT.print('%');
  }
#endif

  return true;
}

bool rpc_client_otaUpdateFinish_impl()
{
#ifdef BLYNK_PRINT
  BLYNK_PRINT.println();
#endif

  // NOTE: on failure, the storage is not closed on purpose:
  // closing may commit (i.e. mark as bootable) the broken image
  if (ota_info.state != OTA_STATE_IN_PROGRESS) {
    BLYNK_LOG("OTA not started");
    return false;
  }
  if (ota_info.offset != ota_info.size) {
    BLYNK_LOG("File size mismatch");
    ota_info.state = OTA_STATE_IDLE;
    return false;
  }

  uint32_t expectedCRC32 = 0;
  if (!rpc_blynk_otaUpdateGetCRC32(&expectedCRC32)) {
    BLYNK_LOG("Cannot get CRC32");
    ota_info.state = OTA_STATE_IDLE;
    return false;
  }
  if (expectedCRC32 != ota_info.crc32) {
    BLYNK_LOG("CRC32 check failed (expected: %08lx, actual: %08lx)",
        (unsigned long)expectedCRC32, (unsigned long)ota_info.crc32);
    ota_info.state = OTA_STATE_IDLE;
    return false;
  }

  BLYNK_LOG("CRC32 verified: %08lx", (unsigned long)ota_info.crc32);

  // Apply the update and restart
  InternalStorage.close();
  ota_info.state = OTA_STATE_APPLY;

  return true;
}

void rpc_client_otaUpdateCancel_impl() {
  BLYNK_LOG("OTA canceled");

  ota_info.state = OTA_STATE_IDLE;
  InternalStorage.close();
}

void ota_run() {
  switch (ota_info.state) {
#if defined(BLYNK_NCP_OTA_PREFETCH)
    case OTA_STATE_PREFETCH: {
      uint8_t prefetch = rpc_blynk_otaUpdatePrefetch();
      if (RPC_OTA_PREFETCH_OK == prefetch) {
        BLYNK_LOG("OTA prefetch OK");
      } else {
        BLYNK_LOG("OTA prefetch FAILED");
      }
      ota_info.state = OTA_STATE_START;
    } break;
#endif
    case OTA_STATE_START: {
      // Set the state first: chunks may arrive while this call is in progress
      ota_info.state = OTA_STATE_IN_PROGRESS;
      rpc_blynk_otaUpdateStart(1024);
    } break;
    case OTA_STATE_APPLY: {
      BLYNK_LOG("Applying the update");
      ota_info.state = OTA_STATE_IDLE;
      delay(10);
      // Apply the update and restart
      InternalStorage.apply();
    } break;
    default: break;
  }
}
