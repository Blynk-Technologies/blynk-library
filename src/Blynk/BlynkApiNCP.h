/**
 * @file       BlynkApiNCP.h
 * @author     Volodymyr Shymanskyy
 * @license    This project is released under the MIT License (MIT)
 * @copyright  Copyright (c) 2023 Volodymyr Shymanskyy
 * @date       Jun 2023
 * @brief      High-level functions
 *
 */

#ifndef BlynkApi_h
#define BlynkApi_h

#if !defined(BLYNK_FIRMWARE_TYPE) && defined(BLYNK_TEMPLATE_ID)
    #define BLYNK_FIRMWARE_TYPE         BLYNK_TEMPLATE_ID
#endif

#if !defined(BLYNK_FIRMWARE_VERSION)
    #define BLYNK_FIRMWARE_VERSION      "0.0.0"
#endif

#if !defined(BLYNK_TEMPLATE_ID) || !defined(BLYNK_TEMPLATE_NAME)
    #error "Please specify your BLYNK_TEMPLATE_ID and BLYNK_TEMPLATE_NAME"
#endif

#if defined(BLYNK_AUTH_TOKEN)
    #error "BLYNK_AUTH_TOKEN is assigned automatically when using Blynk.Edgent, please remove it from the configuration"
#endif

#include <Blynk/BlynkConfig.h>
#include <Blynk/BlynkParam.h>
#include <Blynk/BlynkHandlers.h>

/**
 * Represents high-level functions of Blynk
 */
template <class Proto>
class BlynkApi
{
public:
    BlynkApi() {
    }

    /**
     * Sends value to a Virtual Pin
     *
     * @param pin  Virtual Pin number
     * @param data Value to be sent
     */
    template <typename... Args>
    void virtualWrite(int pin, Args... values) {
        BlynkParam cmd(mem, 0, sizeof(mem));
        cmd.add_multi(values...);

        rpc_buffer_t val = { (uint8_t*)cmd.getBuffer(), cmd.getLength()-1 };
        rpc_blynk_virtualWrite(pin, val);
    }

    /**
     * Sends buffer to a Virtual Pin
     *
     * @param pin  Virtual Pin number
     * @param buff Data buffer
     * @param len  Length of data
     */
    void virtualWriteBinary(int pin, const void* buff, size_t len) {
        rpc_buffer_t val = { (uint8_t*)buff, len };
        rpc_blynk_virtualWrite(pin, val);
    }

    /**
     * Sends BlynkParam to a Virtual Pin
     *
     * @param pin  Virtual Pin number
     * @param param
     */
    void virtualWrite(int pin, const BlynkParam& param) {
        virtualWriteBinary(pin, param.getBuffer(), param.getLength()-1);
    }

    void virtualWrite(int pin, const BlynkParamAllocated& param) {
        virtualWriteBinary(pin, param.getBuffer(), param.getLength()-1);
    }

    /**
     * Command grouping
     */
    void beginGroup() {
        rpc_blynk_beginGroup(0);
    }

    void beginGroup(uint64_t timestamp) {
        rpc_blynk_beginGroup(timestamp);
    }

    void endGroup() {
        rpc_blynk_endGroup();
    }

    /**
     * Handler helpers
     */
    void callWriteHandler(BlynkReq& req, const BlynkParam& param) {
        WidgetWriteHandler handler = GetWriteHandler(req.pin);
        if (handler && (handler != BlynkWidgetWrite)) {
            handler(req, param);
        } else {
            BlynkWidgetWriteDefault(req, param);
        }
    }

    /**
     * Requests Server to re-send current values for all widgets.
     */
    void syncAll() {
        rpc_blynk_syncAll();
    }

    /**
     * Requests App or Server to re-send current value of a Virtual Pin.
     * This will probably cause user-defined BLYNK_WRITE handler to be called.
     *
     * @param pin Virtual Pin number
     */
    template <typename... Args>
    void syncVirtual(Args... pins) {
        BlynkParam cmd(mem, 0, sizeof(mem));
        cmd.add_multi(pins...);
        rpc_buffer_t val = { (uint8_t*)cmd.getBuffer(), cmd.getLength()-1 };
        rpc_blynk_syncVirtual(val);
    }

    /**
     * Sets property of a Widget
     *
     * @experimental
     *
     * @param pin      Virtual Pin number
     * @param property Property name ("label", "labels", "color", ...)
     * @param value    Property value
     */
    template <typename T, typename... Args>
    void setProperty(int pin, const T& property, Args... values) {
        BlynkParam cmd(mem, 0, sizeof(mem));
        cmd.add_multi(values...);

        rpc_buffer_t val = { (uint8_t*)cmd.getBuffer(), cmd.getLength()-1 };
        rpc_blynk_setProperty(pin, ncpStr(property), val);
    }

    template <typename T>
    void setProperty(int pin, const T& property, const BlynkParam& param) {
        rpc_buffer_t val = { (uint8_t*)param.getBuffer(), param.getLength()-1 };
        rpc_blynk_setProperty(pin, ncpStr(property), val);
    }

    template <typename T>
    void setProperty(int pin, const T& property, const BlynkParamAllocated& param) {
        rpc_buffer_t val = { (uint8_t*)param.getBuffer(), param.getLength()-1 };
        rpc_blynk_setProperty(pin, ncpStr(property), val);
    }

    template <typename NAME>
    void logEvent(const NAME& event_name) {
        rpc_blynk_logEvent(ncpStr(event_name), "");
    }

    template <typename NAME, typename DESCR>
    void logEvent(const NAME& event_name, const DESCR& description) {
        rpc_blynk_logEvent(ncpStr(event_name), ncpStr(description));
    }

    template <typename NAME>
    void resolveEvent(const NAME& event_name) {
        rpc_blynk_resolveEvent(ncpStr(event_name));
    }

    template <typename NAME>
    void resolveAllEvents(const NAME& event_name) {
        rpc_blynk_resolveAllEvents(ncpStr(event_name));
    }

    template <typename T, typename T2>
    void setMetadata(const T& field_name, const T2& value) {
        rpc_blynk_setMetadata(ncpStr(field_name), ncpStr(value));
    }

    // TODO: syncMetadata is not supported by BlynkNcpDriver yet:
    // it has no RPC to request a metadata field, and no NCP -> MCU
    // callback to deliver the reply to BLYNK_WRITE(InternalPinMETA).
    // Enable once the driver and NCP firmware provide it.
    /*
    void syncMetadata(const char* field_name) {
        rpc_blynk_syncMetadata(field_name);
    }
    */

protected:

    // The NCP RPC takes C strings: accept the same string types as the regular API
    static const char* ncpStr(const char* s) { return s ? s : ""; }
#if defined(ARDUINO) || defined(SPARK) || defined(PARTICLE)
    static const char* ncpStr(const String& s) { return s.c_str(); }
#endif

    char mem[BLYNK_MAX_SENDBYTES];
};


#endif
