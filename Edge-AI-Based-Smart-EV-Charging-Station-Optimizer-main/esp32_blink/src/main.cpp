#include <Arduino.h>
#include <WiFi.h>
#include "State.h"
#include "config.h"
#include "Peripherals.h"
#include "Network.h"
#include "Telemetry.h"
#include "model.h"
#include "edge_ai.h"
#include "optimization.h"
#include "rpc.h"
#include "attributes.h"



void setup()
{
    //initialize the serial monitor
    Serial.begin(115200);
    dht.begin();  // initialise sesnor
    configTime(0, 0,"pool.ntp.org", "time.nist.gov");
    //config periperals pins
    pinMode(BTN_PLUGIN,INPUT_PULLUP);
    pinMode(BTN_PLUGOUT,INPUT_PULLUP);
    pinMode(RELAY_PIN ,OUTPUT);
    pinMode(LED_GREEN ,OUTPUT);
    pinMode(LED_YELLOW ,OUTPUT);
    pinMode(LED_RED , OUTPUT);

    //connect board to wifi
    connectWiFi();

    //config  mqtt server
    mqtt.setServer(MQTT_SERVER, MQTT_PORT); // MQTT SERVER ADDR OF THINGS AND PORT NUMBER
    // set call back function upon receive a data from the cloud
    mqtt.setCallback(mqttCallback);
    mqtt.setBufferSize(512);
    //connect board to the cloud
    connectMQTT();  //TOKEN, DEVICE ID
   
}

unsigned long now;
unsigned long last_print;

void loop()
{
    //listen to incoming request
    mqtt.loop();

        //push data every 5 sec
        now = millis();
        if((now - last_print) > 5000)
        {
            last_print = now;
            // read data from sensor  // voltage, current,temperature,power,bay status
            sample_sensor();
            //run AI to get predicted
            runEdgeAIInference();
            if (manualOverrideActive == 0)
            {
                // decide load based on the prediction
                runOptimization();
            }
        
            //publish the data
            publishTelemetry();
            

        }
        plug_status();
        updateLeds();

    
}

