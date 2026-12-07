/**
 * @file       main.cpp
 * @author     Volodymyr Shymanskyy
 * @license    This project is released under the MIT License (MIT)
 * @copyright  Copyright (c) 2015 Volodymyr Shymanskyy
 * @date       Mar 2015
 * @brief
 */

/* Fill in information from your Blynk Template here */
//#define BLYNK_TEMPLATE_ID           "TMPxxxxxx"
//#define BLYNK_TEMPLATE_NAME         "Device"

#define BLYNK_FIRMWARE_VERSION        "0.1.0"

//#define BLYNK_DEBUG
#define BLYNK_PRINT stdout
#ifdef RASPBERRY
  #include <BlynkApiWiringPi.h>
#else
  #include <BlynkApiLinux.h>
#endif
#include <BlynkOptionsParser.h>

#ifdef BLYNK_USE_SSL
  #include <BlynkSocketSSL.h>
  static BlynkTransportSocketSSL _blynkTransport;
  BlynkSocketSSL Blynk(_blynkTransport);
#else
  #include <BlynkSocket.h>
  static BlynkTransportSocket _blynkTransport;
  BlynkSocket Blynk(_blynkTransport);
#endif

static const char *auth, *serv, *cafile;
static uint16_t port;

#include <BlynkWidgets.h>

BlynkTimer tmr;

BLYNK_WRITE(V1)
{
    printf("Got a value: %s\n", param[0].asStr());
}

void setup()
{
#ifdef BLYNK_USE_SSL
    if (cafile) {
        _blynkTransport.setRootCAFile(cafile);
    }
#endif
    Blynk.begin(auth, serv, port);
    tmr.setInterval(10000, [](){
      Blynk.virtualWrite(V0, BlynkMillis()/1000);
    });
}

void loop()
{
    Blynk.run();
    tmr.run();
}


int main(int argc, char* argv[])
{
    parse_options(argc, argv, auth, serv, port, cafile);

    setup();
    while(true) {
        loop();
    }

    return 0;
}

