"""Home Assistant update entity that sends the bundled firmware.ota to the dryer over UART."""

from pathlib import Path

import esphome.codegen as cg
from esphome.components import text_sensor, uart, update
import esphome.config_validation as cv
from esphome.const import CONF_RAW_DATA_ID, CONF_STATUS, ENTITY_CATEGORY_DIAGNOSTIC

from .ota_image import validate_ota

AUTO_LOAD = ["text_sensor"]
DEPENDENCIES = ["uart"]

FIRMWARE = Path(__file__).with_name("firmware.ota")

H1HTUpdater = cg.esphome_ns.namespace("h1ht_updater").class_(
    "H1HTUpdater", update.UpdateEntity, cg.Component, uart.UARTDevice
)


def read_firmware():
    try:
        data = FIRMWARE.read_bytes()
        build = validate_ota(data)
    except (OSError, ValueError) as error:
        raise cv.Invalid(f"{FIRMWARE.name} is invalid: {error}. Download the component again.") from error
    return data, build


def validate_firmware(config):
    read_firmware()
    return config


CONFIG_SCHEMA = cv.All(
    update.update_schema(H1HTUpdater, device_class="firmware")
    .extend(
        {
            cv.GenerateID(CONF_RAW_DATA_ID): cv.declare_id(cg.uint8),
            cv.Optional(CONF_STATUS): text_sensor.text_sensor_schema(
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC
            ),
        }
    )
    .extend(uart.UART_DEVICE_SCHEMA)
    .extend(cv.COMPONENT_SCHEMA),
    validate_firmware,
)


async def to_code(config):
    var = await update.new_update(config)
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
    if status := config.get(CONF_STATUS):
        cg.add(var.set_status(await text_sensor.new_text_sensor(status)))
    data, build = read_firmware()
    array = cg.progmem_array(config[CONF_RAW_DATA_ID], list(data))
    cg.add(var.set_firmware(array, len(data), build))
