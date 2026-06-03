#SRSDK Drivers - usb - tinyusb - CMakeLists.txt

target_sources(drivers PRIVATE
${CMAKE_CURRENT_LIST_DIR}/portable/synopsys/dwc2/dcd_dwc2.c
${CMAKE_CURRENT_LIST_DIR}/portable/synopsys/dwc2/dwc2_syna.c
${CMAKE_CURRENT_LIST_DIR}/portable/synopsys/dwc2/dwc2_common.c
${CMAKE_CURRENT_LIST_DIR}/tinyusb-stack/src/class/cdc/cdc_device.c
${CMAKE_CURRENT_LIST_DIR}/tinyusb-stack/src/common/tusb_fifo.c
${CMAKE_CURRENT_LIST_DIR}/tinyusb-stack/src/device/usbd.c
${CMAKE_CURRENT_LIST_DIR}/tinyusb-stack/src/device/usbd_control.c
${CMAKE_CURRENT_LIST_DIR}/tinyusb-stack/src/tusb.c
${CMAKE_CURRENT_LIST_DIR}/tinyusb-stack/src/class/hid/hid_device.c
)

target_include_directories(sdk_includes INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/tinyusb-stack>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/tinyusb-stack/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/config/cdc>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/tinyusb-stack/src/common>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/tinyusb-stack/src/class/hid>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/tinyusb-stack/src/device>
    $<INSTALL_INTERFACE:include/drivers/usb/tinyusb/tinyusb-stack>
    $<INSTALL_INTERFACE:include/drivers/usb/tinyusb/tinyusb-stack/src>
    $<INSTALL_INTERFACE:include/drivers/usb/tinyusb/config/cdc>
    $<INSTALL_INTERFACE:include/drivers/usb/tinyusb/tinyusb-stack/src/common>
    $<INSTALL_INTERFACE:include/drivers/usb/tinyusb/tinyusb-stack/src/class/hid>
    $<INSTALL_INTERFACE:include/drivers/usb/tinyusb/tinyusb-stack/src/device>
)
