// This code is an adaption of the USBtoUSBHostSerial example for Teensy MCU:s

#include "serial-readline.h"
#include "usb-serial-readline.h"
#include "hibouair.h"

enum AppState {
    startup,
    recv_ok_for_ate0,
    recv_ok_for_atv1,
    recv_scandata
} app_state = AppState::startup;

//=============================================================================
// Options
//=============================================================================
// uncomment the line below to output debug information
//#define DEBUG_OUTPUT

// Uncomment the line below to print out information about the USB devices that attach.
#define PRINT_DEVICE_INFO
#define USBBAUD 1000000   //115200

uint32_t baud = USBBAUD;
uint32_t format = USBHOST_SERIAL_8N1;
USBHost myusb;

//=============================================================================
// USB Objects
//=============================================================================

// Optional if you use are possibly going to plug your USB Serial device
// into a USB Hub, you should include one or more USB Hub objects.
// How many? depends as some HUB chips support lets say 4 ports, so if the HUB
// actuall has more than this, than internally it may be made up using multiple
// HUBs and you may need one of the hub objects for each one of these.
USBHub hub1(myusb);
//USBHub hub2(myusb);
//USBHub hub3(myusb);

// There is now two versions of the USBSerial class, that are both derived from a common Base class
// The difference is on how large of transfers that it can handle.  This is controlled by
// the device descriptor, where up to now we handled those up to 64 byte USB transfers.
// But there are now new devices that support larger transfer like 512 bytes.  This for example
// includes the Teensy 4.x boards.  For these we need the big buffer version.
// uncomment one of the following defines for userial
//USBSerial userial(myusb);  // works only for those Serial devices who transfer <=64 bytes (like T3.x, FTDI...)
USBSerial_BigBuffer userial(myusb, 1);   // Handles anything up to 512 bytes
//USBSerial_BigBuffer userial(myusb); // Handles up to 512 but by default only for those > 64 bytesUSBHost myusb;
// We also now have an optional set of parameters for the constructor that allows you to pass in a Vendor ID,
// product ID, what it maps to and the like, to handle USB objects which have underlying USB to serial converters,
// that are known, but not in our list.
//USBSerial_BigBuffer userial(myusb, 1, 0x10c4, 0xea60, USBSerialBase::CP210X, 0); // Handles anything up to 512 bytes

// Define the buffer to use to copy between the two devices
// I am using 512 bytes as that is the largest one that can happen between two T4.x
// if other type devices could easily reduce to something like 64 bytes
char buffer[512];
uint32_t led_on_time = 0;

//=============================================================================
// optional debug stuff
//=============================================================================
#ifdef DEBUG_OUTPUT
#define DBGPrintf Serial.printf
#else
// not debug have it do nothing
inline void DBGPrintf(...)
{ }
#endif

// This sketch can optionally print out when some of these devices are inserted and removed.
#ifdef PRINT_DEVICE_INFO
// If you add devices you may want to extend these structures to include them as well.
USBDriver *drivers[] = {&userial, &hub1};
#define CNT_DEVICES (sizeof(drivers) / sizeof(drivers[0]))
const char *driver_names[CNT_DEVICES] = {"USERIAL", "Hub1"};
bool driver_active[CNT_DEVICES] = {false, false};
#endif

UsbSerialLineReader reader(userial);
JsonDocument doc;

// Show HibouAir sensor data.
void show_sensor(HibouAir &hib)
{
    Serial.printf("  Sensor ID: %06lX\n", hib.getId());
    // Serial.printf("  Beacon Nr: %d\n", hib.beacon_nr);
    // Serial.printf(" Board Type: %d\n", hib.board_type);
    if (hib.board_type == HibouAir::HibouAirType::Co2Noise)
        Serial.printf("      Light: %u dB\n", hib.getNoise());
    else
        Serial.printf("      Light: %u Lux\n", hib.getAls());
    Serial.printf("   Pressure: %.1f hPA\n", hib.getBar());
    Serial.printf("Temperature: %.1f C\n", hib.getTemp());
    Serial.printf("   Humidity: %.1f \%rh\n", hib.getHum());
    if (hib.board_type == HibouAir::HibouAirType::PmSensor) {
        Serial.printf("     PM 1.0: %.1f ug/m3\n", hib.getPM1_0());
        Serial.printf("     PM 2.5: %.1f ug/m3\n", hib.getPM2_5());
        Serial.printf("      PM 10: %.1f ug/m3\n", hib.getPM10());
    }
    Serial.printf("        CO2: %d ppm\n", hib.getCo2());
    Serial.println("");
}

//=============================================================================
// Setup - only runs once
//=============================================================================
void setup()
{
    myusb.begin();
    // pre-Configure the USB Host Serial adapter at startup time
    // Note: versions up till now, this needed to be done after the device connects
    // and at that time the connecton defaulted to 115200
    // In both of these begins below, the actual baud rate specified does not impact the USB communications.
    // it is simply a hint to the devices that allow them to configure other parts of their device.  Example
    // USB to serial devices use this to figure their hardware USART or UART.
    userial.begin(USBBAUD);
    Serial.begin(USBBAUD);

    pinMode(LED_BUILTIN, OUTPUT);
}

//=============================================================================
// loop: continuously called.
//=============================================================================
void loop()
{
    myusb.Task();

    switch (app_state) {
        case AppState::startup:
            // Send Ctrl-C to stop any scan data from BleuIO.
            userial.printf("%c", 0x03);
            delay(1000);
            // Tell BleuIO to turn off echo.
            userial.flush();
            userial.printf("ATE0\r");
            // Next we should receive acknowledge from echo off command.
            app_state = AppState::recv_ok_for_ate0;
            break;

        case AppState::recv_ok_for_ate0:
            reader.poll();
            if (reader.available()) {
                char text[reader.len()];
                reader.read(text);
                if (strncmp("ATE0", text, 4) == 0) {
                    // We got the echo of the 'ATE0', which is expected, so we just ignore it.
                } else if (strncmp("ECHO OFF", text, 8) == 0) {
                    // Echo is now off. Tell BleuIO to enter verbose mode.
                    userial.flush();
                    userial.printf("ATV1\r");
                    // Next we should receive acknowledge from verbose enable command.
                    app_state = AppState::recv_ok_for_atv1;
                }
            }
            break;

        case AppState::recv_ok_for_atv1:
            reader.poll();
            if (reader.available()) {
                char text[reader.len()];
                reader.read(text);
                if (strncmp("VERBOSE ON", text, 10) == 0) {
                    // BleuIO is now in verbose mode so we tell it to start scanning for HibouAir sensors.
                    userial.flush();
                    userial.printf("AT+FINDSCANDATA=FF5B07\r");
                    // Next state will parse the scan data received by BleuIO.
                    app_state = AppState::recv_scandata;
                }
            }
            break;

        case AppState::recv_scandata:
            reader.poll();
            if (reader.available()) {
                char text[reader.len()];
                reader.read(text);
                // Try to deserialise the received JSON data in 'text' into the 'doc' variable.
                DeserializationError err = deserializeJson(doc, text);
                if (err) {
                    Serial.print(F("deserializeJson() failed: "));
                    Serial.println(err.c_str());
                } else if ((doc["SF"] | -1) == 0) {    // Check that the "SF" field is present
                    // Create a HibouAir sensor instance and pass it the JSON object.
                    HibouAir hib(doc);
                    if (hib.beacon_nr == 5) {
                        show_sensor(hib);
                        // Uncomment the two lines below if you would like to see the Bleutooth MAC address of the sensor.
                        // const char *addr = doc["addr"];
                        // Serial.printf("MAC: %s\n", addr);
                    }
                }
            }
            break;

        default:
            break;
    }

    // if the LED has been left on without more activity, turn it off
    if (led_on_time && (millis() - led_on_time > 3)) {
        digitalWrite(LED_BUILTIN, LOW);
        led_on_time = 0;
    }

    // check if the USB virtual serial wants a new baud rate
    // ignore if 0 as current Serial monitor of Arduino sets to 0..
    uint32_t cur_usb_baud = Serial.baud();
    if (cur_usb_baud && (cur_usb_baud != baud)) {
        baud = cur_usb_baud;
        DBGPrintf("DEBUG: baud change: %u\n", baud);
        if (baud == 57600) {
            // This ugly hack is necessary for talking
            // to the arduino bootloader, which actually
            // communicates at 58824 baud (+2.1% error).
            // Teensyduino will configure the UART for
            // the closest baud rate, which is 57143
            // baud (-0.8% error).  Serial communication
            // can tolerate about 2.5% error, so the
            // combined error is too large.  Simply
            // setting the baud rate to the same as
            // arduino's actual baud rate works.
            userial.begin(58824);
        } else {
            userial.begin(baud);
        }
    }

// Optional check for defice changes
#ifdef PRINT_DEVICE_INFO
    check_for_usbhost_device_changes();
#endif
}

// Optional check for defice changes
#ifdef PRINT_DEVICE_INFO
void check_for_usbhost_device_changes()
{
    // Print out information about different devices.
    for (uint8_t i = 0; i < CNT_DEVICES; i++) {
        if (*drivers[i] != driver_active[i]) {
            if (driver_active[i]) {
                Serial.printf("*** Device %s - disconnected ***\n", driver_names[i]);
                driver_active[i] = false;
            } else {
                Serial.printf("*** Device %s %x:%x - connected ***\n", driver_names[i], drivers[i]->idVendor(),
                    drivers[i]->idProduct());
                driver_active[i] = true;

                const uint8_t *psz = drivers[i]->manufacturer();
                if (psz && *psz)
                    Serial.printf("  manufacturer: %s\n", psz);
                psz = drivers[i]->product();
                if (psz && *psz)
                    Serial.printf("  product: %s\n", psz);
                psz = drivers[i]->serialNumber();
                if (psz && *psz)
                    Serial.printf("  Serial: %s\n", psz);
                if (drivers[i] == &userial) {
                    userial.begin(baud);
                }
            }
        }
    }
}
#endif
