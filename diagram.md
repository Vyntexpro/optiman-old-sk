# ESP32-S3 FreeRTOS Task Architecture

```mermaid
flowchart TD
    %% Main app
    A["app_main() / Boot"] --> B["Configure GPIO / Button"]

    %% Device Data Init
    B --> C["Set Default Device Data"]
    C --> D["Read Device Data from NVS / FRAM"]
    D --> E["Create Queues & Semaphores"]
    E --> F["Start Modules / RTOS Tasks"]

    %% RTOS Tasks
    F --> G["buzzer_task\nStack: 4KB\nCore: Unpinned"]
    F --> H["screen_change_task\nStack: 4KB\nCore: Unpinned"]
    F --> I["oled_task\nStack: 10KB\nCore: Unpinned"]
    F --> J["needle_down_time_task\nStack: 6KB\nCore: Unpinned"]
    F --> K["Lis3dhTask\nStack: 6KB\nCore: Unpinned"]
    F --> L["card_with_delay_task\nStack: 3KB\nCore: Unpinned"]
    F --> M["rgb_task\nStack: 5KB\nCore: Unpinned"]
    F --> N["HawkbitTask\nStack: 10KB\nCore: Unpinned"]
    F --> O["auto_login_task\nStack: 4KB\nCore: Unpinned"]
    F --> P["heartbeat_task\nStack: 4KB\nCore: Unpinned"]
    F --> Q["network_status_check\nStack: 4KB\nCore: Unpinned"]
    F --> R["operator_monitoring_task\nStack: 4KB\nCore: Unpinned"]
    F --> S["node_read_task\nStack: 20KB\nCore: Unpinned"]
    F --> T["node_write_task\nStack: 20KB\nCore: Unpinned"]
    F --> U["node_History_write_task\nStack: 20KB\nCore: Unpinned"]

    %% Pinned Tasks
    F --> V["hlw_task\nStack: 4KB\nCore: tskNO_AFFINITY"]
    F --> W["led_task\nStack: 2KB\nCore: 1"]
    F --> X["Internal_rtc_task\nStack: 3KB\nCore: 1"]
    F --> Y["tcpClientReadWriteTask\nStack: 8KB\nCore: 0"]

    %% Button press
    B --> Z{"Button Pressed?"}
    Z -->|Yes| AA["Notify buzzer_task & Start SoftAP"]
    Z -->|No| AB["Continue Main Loop"]

    %% Task Interactions
    K --> S
    L --> T
    V --> T
    G --> AA
    Y --> N
```
