"""notamesh: the notamesh 4.3 garland effects for an ESPHome addressable light.

notamesh:
  id: garland_engine
light:
  - platform: ...
    effects:
      - notamesh_demo: { name: "Demo" }
      - notamesh_night: { name: "Night light" }
      - notamesh_mode: { name: "17 Plasma 1", mode: 17 }
      - notamesh_star: { name: "Waves", effect: waves }  # the star only: 12 points in the order of star_effects.h
"""

import esphome.codegen as cg
from esphome.components.light.effects import register_addressable_effect
from esphome.components.light.types import AddressableLightEffect
import esphome.config_validation as cv
from esphome.const import CONF_EFFECT, CONF_ID, CONF_MODE, CONF_NAME

DEPENDENCIES = ["light"]

CONF_NOTAMESH_ID = "notamesh_id"
MAX_MODE = 121  # 0..41: effects, 42..121: running fire
# The numbers of StarEffect in star_effects.h, in order.
STAR_EFFECTS = {
    name: number
    for number, name in enumerate(
        ("twinkle", "beam", "comet", "waves", "burst", "frost", "ember", "stroke", "outline", "carousel", "swirl", "flower",
         "heartbeat", "rocket", "meteor", "demo")
    )
}

# esphome::notamesh_esp, not esphome::notamesh: otherwise, in YAML lambdas (using namespace esphome), the name
# notamesh:: is ambiguous with the engine namespace ::notamesh.
notamesh_ns = cg.esphome_ns.namespace("notamesh_esp")
NotameshComponent = notamesh_ns.class_("NotameshComponent", cg.Component)
NotameshModeEffect = notamesh_ns.class_("NotameshModeEffect", AddressableLightEffect)
NotameshDemoEffect = notamesh_ns.class_("NotameshDemoEffect", AddressableLightEffect)
NotameshNightEffect = notamesh_ns.class_("NotameshNightEffect", AddressableLightEffect)
NotameshStarEffect = notamesh_ns.class_("NotameshStarEffect", AddressableLightEffect)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(NotameshComponent),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)


@register_addressable_effect(
    "notamesh_mode",
    NotameshModeEffect,
    "Notamesh",
    {
        cv.GenerateID(CONF_NOTAMESH_ID): cv.use_id(NotameshComponent),
        cv.Required(CONF_MODE): cv.int_range(min=0, max=MAX_MODE),
    },
)
async def notamesh_mode_effect_to_code(config, effect_id):
    parent = await cg.get_variable(config[CONF_NOTAMESH_ID])
    var = cg.new_Pvariable(effect_id, config[CONF_NAME])
    cg.add(var.set_parent(parent))
    cg.add(var.set_mode(config[CONF_MODE]))
    return var


@register_addressable_effect(
    "notamesh_demo",
    NotameshDemoEffect,
    "Demo",
    {
        cv.GenerateID(CONF_NOTAMESH_ID): cv.use_id(NotameshComponent),
    },
)
async def notamesh_demo_effect_to_code(config, effect_id):
    parent = await cg.get_variable(config[CONF_NOTAMESH_ID])
    var = cg.new_Pvariable(effect_id, config[CONF_NAME])
    cg.add(var.set_parent(parent))
    return var


@register_addressable_effect(
    "notamesh_night",
    NotameshNightEffect,
    "Night light",
    {
        cv.GenerateID(CONF_NOTAMESH_ID): cv.use_id(NotameshComponent),
    },
)
async def notamesh_night_effect_to_code(config, effect_id):
    parent = await cg.get_variable(config[CONF_NOTAMESH_ID])
    var = cg.new_Pvariable(effect_id, config[CONF_NAME])
    cg.add(var.set_parent(parent))
    return var


@register_addressable_effect(
    "notamesh_star",
    NotameshStarEffect,
    "Star",
    {
        cv.GenerateID(CONF_NOTAMESH_ID): cv.use_id(NotameshComponent),
        cv.Required(CONF_EFFECT): cv.enum(STAR_EFFECTS, lower=True),
    },
)
async def notamesh_star_effect_to_code(config, effect_id):
    parent = await cg.get_variable(config[CONF_NOTAMESH_ID])
    var = cg.new_Pvariable(effect_id, config[CONF_NAME])
    cg.add(var.set_parent(parent))
    cg.add(var.set_effect(STAR_EFFECTS[config[CONF_EFFECT]]))
    return var
