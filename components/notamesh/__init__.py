"""notamesh: the notamesh 4.3 garland effects for an ESPHome addressable light.

notamesh:
  id: garland_engine
  star_ring: rays  # the star only: the ring is on the rays; without this line, or with notches, opposite the valleys
light:
  - platform: ...
    effects:
      - notamesh_demo: { name: "Demo" }
      - notamesh_night: { name: "Night light" }
      - notamesh_mode: { name: "17 Plasma 1", mode: 17 }
      - notamesh_star: { name: "Waves", effect: waves }  # the star only: 12 points in the order of star_effects.h
      - notamesh_strip: { name: "Effect 07", effect: effect_07 }  # the iDeal Led strip only
      - notamesh_curtain: { name: "Effect 07", effect: effect_07 }  # the iDeal Led curtain only, a grid of 20 x 20
      - notamesh_gallery: { name: "Gallery" }  # the curtain only: the pictures from the list of play_gallery
"""

import esphome.codegen as cg
from esphome.components.light.effects import register_addressable_effect
from esphome.components.light.types import AddressableLightEffect
import esphome.config_validation as cv
from esphome.const import CONF_EFFECT, CONF_ID, CONF_MODE, CONF_NAME

DEPENDENCIES = ["light"]

CONF_NOTAMESH_ID = "notamesh_id"
CONF_STAR_RING = "star_ring"
MAX_MODE = 121  # 0..41: effects, 42..121: running fire
# The numbers of StarEffect in star_effects.h, in order.
STAR_EFFECTS = {
    name: number
    for number, name in enumerate(
        ("twinkle", "beam", "comet", "waves", "burst", "frost", "ember", "stroke", "outline", "carousel", "swirl", "flower",
         "heartbeat", "rocket", "meteor", "demo")
    )
}
# The numbers of StripEffect in strip_effects.h, in order.
STRIP_EFFECTS = {
    name: number
    for number, name in enumerate(
        (*(f"effect_{i:02}" for i in range(1, 11)), *(f"style_{i:02}" for i in range(1, 11)),
         "picture_stars", "picture_segments", "picture_wave", "picture")
    )
}
# The numbers of CurtainEffect in curtain_effects.h, in order; there is no effect 09.
CURTAIN_EFFECTS = {f"effect_{i:02}": number for number, i in enumerate((*range(1, 9), 10, 11, 12))}

# esphome::notamesh_esp, not esphome::notamesh: otherwise, in YAML lambdas (using namespace esphome), the name
# notamesh:: is ambiguous with the engine namespace ::notamesh.
notamesh_ns = cg.esphome_ns.namespace("notamesh_esp")
NotameshComponent = notamesh_ns.class_("NotameshComponent", cg.Component)
NotameshModeEffect = notamesh_ns.class_("NotameshModeEffect", AddressableLightEffect)
NotameshDemoEffect = notamesh_ns.class_("NotameshDemoEffect", AddressableLightEffect)
NotameshNightEffect = notamesh_ns.class_("NotameshNightEffect", AddressableLightEffect)
NotameshStarEffect = notamesh_ns.class_("NotameshStarEffect", AddressableLightEffect)
NotameshStripEffect = notamesh_ns.class_("NotameshStripEffect", AddressableLightEffect)
NotameshCurtainEffect = notamesh_ns.class_("NotameshCurtainEffect", AddressableLightEffect)
NotameshGalleryEffect = notamesh_ns.class_("NotameshGalleryEffect", AddressableLightEffect)

# Layout of the inner ring of the star: StarRing in star_effects.h.
StarRing = cg.global_ns.namespace("notamesh").enum("StarRing", is_class=True)
STAR_RINGS = {"notches": StarRing.kNotches, "rays": StarRing.kRays}

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(NotameshComponent),
        cv.Optional(CONF_STAR_RING): cv.enum(STAR_RINGS, lower=True),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    if CONF_STAR_RING in config:
        cg.add(var.star().set_ring(config[CONF_STAR_RING]))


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


@register_addressable_effect(
    "notamesh_strip",
    NotameshStripEffect,
    "Strip",
    {
        cv.GenerateID(CONF_NOTAMESH_ID): cv.use_id(NotameshComponent),
        cv.Required(CONF_EFFECT): cv.enum(STRIP_EFFECTS, lower=True),
    },
)
async def notamesh_strip_effect_to_code(config, effect_id):
    parent = await cg.get_variable(config[CONF_NOTAMESH_ID])
    var = cg.new_Pvariable(effect_id, config[CONF_NAME])
    cg.add(var.set_parent(parent))
    cg.add(var.set_effect(STRIP_EFFECTS[config[CONF_EFFECT]]))
    return var


@register_addressable_effect(
    "notamesh_curtain",
    NotameshCurtainEffect,
    "Curtain",
    {
        cv.GenerateID(CONF_NOTAMESH_ID): cv.use_id(NotameshComponent),
        cv.Required(CONF_EFFECT): cv.enum(CURTAIN_EFFECTS, lower=True),
    },
)
async def notamesh_curtain_effect_to_code(config, effect_id):
    parent = await cg.get_variable(config[CONF_NOTAMESH_ID])
    var = cg.new_Pvariable(effect_id, config[CONF_NAME])
    cg.add(var.set_parent(parent))
    cg.add(var.set_effect(CURTAIN_EFFECTS[config[CONF_EFFECT]]))
    return var


@register_addressable_effect(
    "notamesh_gallery",
    NotameshGalleryEffect,
    "Gallery",
    {
        cv.GenerateID(CONF_NOTAMESH_ID): cv.use_id(NotameshComponent),
    },
)
async def notamesh_gallery_effect_to_code(config, effect_id):
    # The gallery and the night light of the curtain are only in a firmware with this effect
    cg.add_define("USE_NOTAMESH_GALLERY")
    parent = await cg.get_variable(config[CONF_NOTAMESH_ID])
    var = cg.new_Pvariable(effect_id, config[CONF_NAME])
    cg.add(var.set_parent(parent))
    return var
