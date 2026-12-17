"""Home Assistant climate entity for the dryer's own thermostat."""

import esphome.codegen as cg
from esphome.components import climate

H1HTClimate = cg.esphome_ns.namespace("h1ht_updater").class_(
    "H1HTClimate", climate.Climate
)

CONFIG_SCHEMA = climate.climate_schema(H1HTClimate)


async def to_code(config):
    await climate.new_climate(config)
