"""A light around a strip that was made of two different ones: red and blue change places on the part from-to.

light:
  - platform: notamesh
    id: strip_fixed
    internal: true
    source_id: strip  # the strip; the same indexes, from 0
    swap_red_blue: { from: 200, to: 212 }

Then the segments of the partition light use strip_fixed instead of strip (see swap_red_blue_light.h).
"""

import esphome.codegen as cg
from esphome.components import light
import esphome.config_validation as cv
from esphome.const import CONF_FROM, CONF_NUM_LEDS, CONF_OUTPUT_ID, CONF_SOURCE_ID, CONF_TO
import esphome.final_validate as fv

from . import notamesh_ns

CONF_SWAP_RED_BLUE = "swap_red_blue"

SwapRedBlueLight = notamesh_ns.class_("SwapRedBlueLight", light.AddressableLight)


def validate_range(value):
    if value[CONF_FROM] > value[CONF_TO]:
        raise cv.Invalid(f"from ({value[CONF_FROM]}) is greater than to ({value[CONF_TO]})")
    return value


CONFIG_SCHEMA = light.ADDRESSABLE_LIGHT_SCHEMA.extend(
    {
        cv.GenerateID(CONF_OUTPUT_ID): cv.declare_id(SwapRedBlueLight),
        cv.Required(CONF_SOURCE_ID): cv.use_id(light.AddressableLightState),
        cv.Required(CONF_SWAP_RED_BLUE): cv.All(
            cv.Schema({cv.Required(CONF_FROM): cv.positive_int, cv.Required(CONF_TO): cv.positive_int}),
            validate_range,
        ),
        cv.Optional(light.CONF_POWER_ESTIMATION): cv.invalid("power_estimation belongs to the strip in source_id"),
    }
)


def final_validate(config):
    num_leds = fv.get_declaring_config(config[CONF_SOURCE_ID]).get(CONF_NUM_LEDS)
    if num_leds is not None and config[CONF_SWAP_RED_BLUE][CONF_TO] >= num_leds:
        raise cv.Invalid(f"to must be less than the length of the strip ({num_leds})", [CONF_SWAP_RED_BLUE, CONF_TO])


FINAL_VALIDATE_SCHEMA = final_validate


async def to_code(config):
    swap = config[CONF_SWAP_RED_BLUE]
    source = await cg.get_variable(config[CONF_SOURCE_ID])
    var = cg.new_Pvariable(config[CONF_OUTPUT_ID], source, swap[CONF_FROM], swap[CONF_TO])
    await cg.register_component(var, config)
    await light.register_light(var, config)
