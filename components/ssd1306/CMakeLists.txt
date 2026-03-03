set(component_srcs  "Ssd1306CommandHandler.c" "Ssd1306ProtocolHandler.c" )

idf_component_register(SRCS "${component_srcs}"
                       INCLUDE_DIRS ".")