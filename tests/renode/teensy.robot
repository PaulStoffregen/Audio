*** Settings ***
Test Setup                       Setup
Test Teardown                    Teardown

*** Test Cases ***
Should Run Registered Teensy Tests
    Execute Command              include @tests/renode/teensy.resc
    Create Terminal Tester       sysbus.lpuart6    timeout=20
    Start Emulation
    Wait For Line On Uart        TEENSY_TESTS_OK