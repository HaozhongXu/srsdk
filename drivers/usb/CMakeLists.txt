# SRSDK USB Driver - CMakeLists.txt

add_subdirectory(tinyusb)

target_sources(drivers PRIVATE
${CMAKE_CURRENT_LIST_DIR}/syna-hal-tinyusb.c
${CMAKE_CURRENT_LIST_DIR}/usb.c
${CMAKE_CURRENT_LIST_DIR}/usb_dev.c
${CMAKE_CURRENT_LIST_DIR}/usb_phy.c
${CMAKE_CURRENT_LIST_DIR}/usb_queue.c
${CMAKE_CURRENT_LIST_DIR}/usb_hid.c
${CMAKE_CURRENT_LIST_DIR}/usb_descriptors.c
)

# Keep USB CDC APIs linkable for HID-only builds where CDC is disabled.
if(CONFIG_MODULE_USB_CDC_ENABLED)
    target_sources(drivers PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/usb_cdc.c
    )
else()
    target_sources(drivers PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/usb_cdc_stub.c
    )
endif()

target_include_directories(sdk_includes INTERFACE
$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}>
$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/tinyusb/config/cdc/>
$<INSTALL_INTERFACE:include/drivers/usb>
$<INSTALL_INTERFACE:include/drivers/usb/tinyusb/config/cdc/>
)
