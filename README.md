# Version Update Log
  ## OPTIMAN_FIRMWARE_ALPHA_V-1.7
      **Release Date:** [26-08-2025]
      **Changes:**
          1.  **Update:** device configuration Card update in html .
          2.  **Update:** device mac address also printed on html

  ## OPTIMAN_FIRMWARE_ALPHA_V-1.4
      **Release Date:** [11-04-2025]
      **Changes:**
          1.  **Update:** Screens added for reply from server "Server Updated Successfully".
          2.  **Update:** Screens added for late reply from server "Server responce awaited" ( also indicate that server is busy at the moment).
          3.  **Update:** Screens added for caredential caard scan "Card Scanned Succesfully".
          4.  **Update:** Buzzer notification for each card scan.
          5.  **Update:** No. of tries and delay (after api sent to server) to recive responce from server.
  ## OPTIMAN_FIRMWARE_ALPHA_V-1.3
      **Release Date:** [09-04-2025]
      **Changes:**
          1.  **Resolved:** Issue with last operation card.
          2.  **Update:** perameters updation using AP mode using html (number of tries, delay)
          3.  **Update:** LED notification at last operation card scan.
          4.  **Update:** server connectivity symbol at last operation.
          5.  **Resolved:** heartbeat issue at login check (system restarts some times)


  ## OPTIMAN_FIRMWARE_ALPHA_V-1.2
      **Release Date:** [05-04-2025]
      **Changes:**
          1.  **Resolved:** Issue with Wi-Fi password handling of special characters.

  ## OPTIMAN_FIRMWARE_ALPHA_V-1.1
      **Release Date:** [24-03-2025]
      **Changes:**
          1.  **Updated:** OLED library and display screens for improved functionality and user interface.
          2.  **Resolved:** Wi-Fi connectivity problems.
          3.  **Updated:**Stopped HLW section of code.
          4.  **Updated:** Wifi Provisioning via credential cards 
          5.  **Update:** stoage of crededntials and perameters in FRAM

# Table of Content

[[_TOC_]]
# SmartKnit
The SmartKnit project is dedicated to establishing seamless connectivity between ESP32 devices and a central server, providing real-time insights into the status of each knitting machine and order through an intuitive dashboard. Additionally, the system incorporates an automated operator daily wage calculation feature.

## Operational Mechanism

The system employs RFID cards assigned to both operators and product bundles, managed through a user-friendly dashboard interface. Admins can create orders and bundles, associating them with specific machines using a programmer card. Each machine is equipped with a SmartKnit device, and operations are assigned to individual machines. In the field, machine operators use their designated login cards for efficient login and logout procedures. Upon completing an operation on a specific bundle, a unit card (also referred to as a bundle card) is scanned on the device. This process accurately records the number of units produced on that machine. The bundle, along with its corresponding card, is then transferred to the next operation-specific machine. An LCD on the SmartKnit device provides on-site status updates, including operator ID, current order number, needle-down time, and the number of pieces completed. Simultaneously, the dashboard offers a comprehensive view of real-time information, including order status, machine availability, and operator activities.

## Quick Start Guide

To initiate the quick start process, please refer to the following link for installing necessary dependencies on your personal computer. Once the basic dependencies are in place, proceed to install ESP-MDF, ensuring compatibility with esp-idf. Following a successful ESP-MDF installation, clone the repository onto your HOST machine. Execute the provided commands within the main directory of the project to facilitate a smooth setup.

<details><summary>in windows OS</summary>

idf.py build

idf.py -p COMx flash monitor
</details>

<details><summary>in linux OS</summary>

ls /dev/tty*

sudo chmod 666 /dev/ttyUSB

idf.py build

idf.py -p /dev/ttyUSB flash monitor
</details>

# Device-Side APIs Supported


## Session Token API:

The Session Token API is responsible for reading the session token and verifying its correctness. When a session token is received, this API checks its validity by making a request to the backend server. If the session token is correct and authorized, the API allows access to other APIs and functionalities. This API acts as a gateway to ensure that only authenticated users can access the system.

## Card Scan API:

The Card Scan API is used to scan card data and send it to the backend server for processing. Once the card data is received by the backend, it is stored and can be retrieved later. The scanned card data can then be exhibited on an `LCD display` or graphical user interface (GUI) to provide relevant information to the user. This API facilitates the interaction between the card scanner hardware and the backend system.

## Logout API:

The Logout API is responsible for handling the logout functionality. If a card has already been scanned during the login process, this API ensures that the user is logged out. It invalidates the session token associated with the scanned card, preventing further access to restricted functionalities. The Logout API helps maintain security and prevents unauthorized access once a user has completed their session.

## Heartbeat API:

The Heartbeat API continuously retrieves data from the backend server. It regularly sends requests to the server to check for any updates or changes. The API uses a flag or `indicator` provided by the server to determine if there have been any modifications to the data stored on the backend. If the flag indicates that data has changed, the `Heartbeat` API triggers the retrieval of the updated information. This API helps keep the system synchronized with the latest data and ensures `real-time updates` are reflected.

# Buzzer

This device is equipped with a buzzer that emits a brief beep sound for approximately `200 milliseconds` on specific events. One such event is a successful response to a card scan, where the device acknowledges a valid card scan by activating the buzzer momentarily. This audible feedback provides a confirmation to the user that the card scan was successful.

In addition to the card scan event, the buzzer is also utilized for other alarm-related purposes. When triggered by certain conditions or events, such as `system errors or critical alerts`, the buzzer emits distinct sounds or patterns to alert the user. These audible alarms help draw immediate attention to important notifications or potential issues that require user intervention.

# Features of LCD

The Smart Knit device is distinguished by its user-friendly LCD screen, fostering seamless interaction between operators and the device. This LCD screen serves as a vital conduit, delivering crucial information about task progress, current order status, and real-time updates. Through the LCD screen, operators gain effortless access to ongoing operation progress, including the number of pieces produced or completed. Key identifiers such as User ID, Machine ID, Order ID, and Operation ID are prominently displayed, ensuring precise identification and tracking of specific processes.

The intuitive design and user-centric layout of the LCD screen play a pivotal role in presenting information in a clear and easily understandable format. This intuitive interface empowers operators, enabling them to make well-informed decisions and ensuring efficient monitoring of the device's activities. The LCD screen acts as a comprehensive interface, offering operators real-time insights into progress, order status, and system connectivity. Its user-friendly design and clear visual cues not only enhance the overall user experience but also significantly contribute to improved productivity and informed decision-making. Operators can rely on this sophisticated display to navigate tasks, monitor progress, and interact effectively with the Smart Knit device, making it an indispensable asset in any operational setting.

With its intuitive design and user-centric layout, the LCD screen presents information in a clear and easily understandable format. This empowers operators to make informed decisions and ensures efficient monitoring of the device's activities.

In summary, the LCD screen on the device acts as a comprehensive interface, offering operators real-time insights into progress, order status, and system connectivity. Its user-friendly design and clear visual cues enhance the overall user experience and contribute to improved productivity and decision-making.

## Programmer Mode:
The device also provides a programmer mode, which allows it to function exclusively as a card-scanning device. When the programmer mode is enabled, the device ceases to access any server APIs and instead focuses solely on card-scanning functionality.
This feature is particularly useful when we need to add an operator card tag or the bundle card associated with a specific order. Instead of manually entering the card tag, we can easily switch the device to programmer mode and utilize real-time card scanning to capture and input the required data.
By leveraging this capability, we streamline the process of adding operator card tags or bundle card information, eliminating the need for manual entry and enhancing efficiency

## LCD Screen Pages

Smart Knit device has a 0.96” LCD which has two screens to display real-time data one is an operation mode screen and the other one is a programmer mode screen. 

### Operations Mode:
In Operation Mode, the Smart Knit device offers comprehensive insights through its three distinct screens, each focusing on specific real-time data sets, ensuring a user-friendly interface and efficient monitoring capabilities. One can change operation mode screen by scanning screen toggle card. The following real-time data of the user and the order is displayed on the screen when devices are in operation mode. 

**I.	First Screen (Operator Screen):**  
The initial screen prominently displays essential information, including the User ID, Pieces Made, and Bundle Size. This concise presentation allows users to quickly assess production progress, track the number of items manufactured, and monitor the size of the current production bundle.
-	User ID: The unique identifier of the user.
-	Pieces Made: The number of pieces produced.
-	Bundle Size: The current bundle size  

**II.	Second Screen (Order Info Screen):**  
Transitioning to the second screen provides a detailed overview of the machinery in use. Here, users can access the Machine ID, Order ID, and Operation ID. This screen offers specific identifiers for the equipment, the ongoing order, and the particular operation within that order, enabling precise tracking and management.
-	Machine ID: The identifier of the machine in use.
-	Order ID: The identifier of the current order.
-	Operation ID: The identifier of the current operation.

**III.	Third Screen (Machine Needle time & Energy Parameter):**  
The final screen in Operation Mode delves into intricate operational metrics, enhancing monitoring capabilities. This screen provides data on Needle Time, Average Power Consumption, Current, and Voltage consumed by the machine. By displaying these parameters, users gain insight into the machine's performance, power efficiency, and energy consumption, facilitating informed decision-making and optimizing operational efficiency.   

This thoughtful arrangement of real-time data across the three screens ensures that users can easily navigate and access the information most pertinent to their tasks, enhancing productivity and enabling seamless management of the Smart Knit device during its operational phases
	Needle Time: The needle time shows the efficiency of worker. It shows how efficiently worker utilizes the machine.  
-	Average Power: The average power consumption during operation.
-	Voltage: The Voltage of the machine during operation.
-	Current: The current consumption of the machine during operation.
###	Programmer Mode: 
In programmer mode when the device disconnects from the server and becomes a card-scanning device to add RFID tags in the smart knit front end the following data will show on the device when the device goes into programmer mode.  
**IP Address:** The IP address of the device is automatically assigned by the router. This address is required for communication and will need to be entered into the front end when the device enters programmer mode.   
**Device MAC Address:** The device's unique MAC address serves as an identifier for networking purposes. This address is an essential component for device communication and operation.


# Energy Monitoring Capability

The device is equipped with an advanced energy monitoring capability that enables efficient tracking and management of power usage. This feature allows operators to monitor and analyze the energy consumption of the device, providing valuable insights for optimizing energy efficiency and reducing overall power consumption.

The energy monitoring capability includes various components and functionalities:

- **Real-Time Power Monitoring:** The device continuously measures and displays real-time power usage data. This information is typically presented on the LCD screen or through a dedicated interface, allowing operators to stay informed about the device's current power consumption.

- **Historical Data Analysis:** The device records and stores energy consumption data over time, enabling operators to analyze power usage patterns and trends. This feature facilitates the identification of peak usage periods, energy-intensive operations, and potential areas for optimization.

- **Energy Efficiency Metrics:** The energy monitoring capability may include metrics and indicators that provide insights into the device's energy efficiency. These metrics can include efficiency ratios, power factor, energy consumption per operation, or other relevant measures that help operators assess and improve the device's overall energy performance.

- **Alarms and Notifications:** The device can be programmed to generate alarms or notifications based on predefined energy thresholds or abnormal power consumption levels. This feature alerts operators to potential energy wastage or anomalies, enabling prompt action to rectify issues and optimize energy usage.  
- **Needle Time Calculation:** The device is equipped with the capability to compute the needle time of the machine. This computation is triggered when the current value, as set by the server, reaches or exceeds an initial Current Limit. Upon reaching this threshold, the device initiates the calculation of needle time. Furthermore, if the current surpasses the Max Current Limit, the device activates a notification alert to signal an anomaly from the machine. This sophisticated system ensures timely monitoring and alerting, enhancing the overall operational efficiency and safety of the machine.

# LED Indications:

The Smart Knit device features a sophisticated RGB light indicators system designed to convey crucial information about machine status, user login, and network connectivity. 
## Default RGB Setting:

1.  ### Status RGB LED:
This RGB LED serves as an indicator for the success and failure status during card scans. If the device ready to scan card this RGB glows Blue and if due to any reason it does not ready to scan card it glows RED
Blinking Green: Indicates a successful card scan (5-second blink).
Blinking Red: Signifies a failed card scan (5-second blink).

2.  ### User Login RGB LED:
This LED provides insights into the user login status.
Solid Green: Indicates an active user session; a user is currently logged in.
Solid Red: Indicates no active user session; no user is logged in.

3. ### Network Connectivity RGB LED:
Solid Green: Indicates that device is ready to scan card and there is no networking issue.
Solid Red: Indicates that there is any networking issue.
This intuitive RGB indicator system ensures quick and clear visual cues, allowing users to understand the machine's operational status, user login status, and network connectivity at a glance.  
## Customization of RGB and buzzer Setting:
The Smart Knit RGB LEDs are designed with advanced functionality, allowing real-time configuration of color and status indicators. The server facilitates dynamic adjustment of RGB colors, blinking frequency, and the number of repetitions for the LEDs. Additionally, users can control the blinking duration and the number of times the buzzer blinks, all in real-time. This sophisticated feature set provides unparalleled flexibility, enabling seamless customization of visual and auditory alerts, contributing to an enhanced user experience and efficient communication of system status



# Benefits LED Indications:

The implementation of RGB indication offers several valuable benefits:   
**Visual Feedback:**  
LED indications provide clear visual cues regarding the device's current status and actions, enabling users to quickly grasp its activities.  
**Real-Time Updates:**  
Users receive instant updates on critical aspects such as Wi-Fi connectivity, user login status, server health, and card scanning activities in real-time.  
**Operational Awareness:**  
LED indicators ensure users are constantly aware of the device's operational health, allowing them to promptly identify and address any potential issues.  
**User Presence Confirmation:**  
The blue LED confirms user login, enhancing security by visually validating when a user is actively logged in and utilizing the device.  
**Server Status Monitoring:**  
The RGB LED's color variations reflect the server's status, enabling users to monitor its availability and connectivity at a glance.  
**Card Scanning Convenience:**  
Users are alerted when the device is ready to scan a card, streamlining the card authentication process and making it more intuitive.  
**Scan Success and Failure Feedback:**  
The blinking green and red LEDs provide immediate feedback on the success or failure of a card scan, minimizing uncertainty during authentication attempts.  
**Troubleshooting Support:**  
LED indications assist users in swiftly identifying specific statuses or problem areas, aiding in rapid troubleshooting and issue resolution.  
**User-Friendly Interaction:**  
By adding a visual layer of interaction, LED indications enhance user experience, complementing other forms of device communication and making interactions more intuitive.  
**Efficient Monitoring:**    
Users can efficiently monitor overall device operation, server connections, and user interactions without solely relying on screens or software, streamlining the monitoring process.  
# Offline History.
The Smart Knit device is equipped with a sophisticated offline history module, meticulously engineered to maintain uninterrupted functionality even in instances of network unavailability. Specifically designed to guarantee continuous operation, this module allows the device to locally store up to 500 scanned cards when a user is logged in. It is important to note that in cases where no user is logged in, no historical data is saved, ensuring data privacy and security.

In scenarios where network connectivity is reestablished, the offline history seamlessly integrates with the server. This automatic data transfer mechanism ensures that no critical information is lost, even during periods of limited network access. By facilitating the secure storage and subsequent synchronization of all scanned card data, this offline history feature fortifies the device's reliability.

This robust solution empowers users with the confidence to utilize the Smart Knit device without concerns about data integrity. Regardless of challenging network conditions, the device ensures that vital data remains uncompromised, underscoring its dependability and enhancing the overall user experience.
![image](uploads/35f85cc790f0ccf62f07a87c68053533/image.png)
# RFID Card Types.
## User Login Card:
The User Login Card serves as an identity credential for operators. Before initiating any operation, the operator must log in using this card. Once logged in, the operator can commence work. Upon completion of tasks, the same card is scanned again for the operator to log out.
## Bundle Card:
The Bundle Card is designated for specific production bundles. When a valid bundle card is scanned on a device where an operator is logged in, the device displays the number of pieces completed within that bundle. This functionality allows for efficient tracking and management of bundle production.
## Programmer Card:
The Programmer Card facilitates the transition of the device between programmer and operation modes. When this card is scanned, it enables the user to switch the device's mode between programming and operational states, ensuring flexibility in device functionality.
## Screen Toggle Card:
The Screen Toggle Card is utilized to switch between screens on the device while operating in operation mode. By scanning this card, users can seamlessly navigate and toggle between different screens, enhancing user experience and ease of operation.
## Credential Re-setter Card:
The Credential Re-setter Card provides a secure method to reset the device's credentials. Upon scanning this card, the device prompts the user to switch it into programmer mode. Once in programmer mode, the device activates its AP (Access Point) mode for Wi-Fi, making it ready for onboarding and subsequent configuration. This card ensures a streamlined process for device credential management and setup.
# Smart Knit Credential Setter Technique.
**Using Smart Knit Onboarding App:**  
With the SK mobile app, we have the capability to configure the device's WIFI credentials and server IP address. To initiate this process, the first step entails scanning the credential reset card, followed by transitioning the device into programmer mode. Subsequently, the device will activate its web server, allowing for the transmission of essential parameters. Successful transmission of these values will prompt the device to respond with an 'Ok' confirmation and reflect the updated information on the mobile app interface. The ensuing section outlines the various case scenarios in which this operation can be executed.
 
```mermaid
graph TD;

  case1 --> credential_card_scan;
  credential_card_scan --> AP_Mode;

  case2 --> credential_empty;
  credential_empty --> AP_Mode;
  
  case3 --> Wrong_credential;
  Wrong_credential --> try_to_connect_ap_5_time;
  
  case5 --> Ap_unavailible;
  Ap_unavailible --> try_to_connect_ap_5_time;
  try_to_connect_ap_5_time --> AP_STA_Mode;
   
  case6 --> AP_found;
  AP_found --> STA_Mode
```

**Using Smart Knit Credential Setter Device:**  
We can set smart knit credential setter using credential setter device for which we have to connect main module with device and then passed credential using UART 

# Extra things are handled by the device to make it fail-safe.

- **Auto-Re-Login Feature:**

The device is equipped with an auto-login feature that ensures uninterrupted access for operators, even in the event of power or internet issues. This feature automatically monitors the device's connection to the backend and takes proactive measures to maintain the operator's login status.

In case of a power or internet disruption, the auto-login feature initiates a background process to check the connectivity status with the backend. If the device detects that the connection has been restored, it automatically re-establishes the login session for the operator.

This feature offers significant benefits, especially in situations where power outages or intermittent internet connectivity can disrupt the login status. By automatically checking the backend and logging the user, it eliminates the need for manual intervention and ensures a seamless user experience.

- **Code Refactoring for Handling Null Values in JSON Packets:**

Refactoring was performed to address the issue of null values being sent by the server in JSON packets. Previously, these null values were misleading in the embedded C code logic, as they were interpreted as empty strings. The code logic has now been modified to handle empty characters appropriately, ensuring accurate processing of the received packets.

- **Handling Initialization of Backend Variables:**

Certain variables sent by the server lacked meaningful initialized data, leading to potential issues on the device side. To address this, the code now includes handling mechanisms for these variables. Proper initialization logic has been implemented to ensure that the variables have meaningful values, reducing the likelihood of errors or unexpected behavior.

- **Update to RFID Card Reader Logic for Enhanced Experience:**

An enhancement was made to the RFID card reader logic to improve the overall user experience. Previously, there were instances where the RFID cards would become stuck during operation. This issue has been resolved by replacing the malfunctioning RFID card reader with a functional one, ensuring smoother and uninterrupted card reading.