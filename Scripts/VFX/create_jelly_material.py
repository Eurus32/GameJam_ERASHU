"""
Jöle (jelly/slime) master materyalini ve Material Instance'larını oluşturur.

Çalıştırma:
    Unreal Editor > Tools > Execute Python Script... > bu dosyayı seç.
    (Menüde yoksa: Edit > Plugins > "Python Editor Script Plugin" aç, editörü yeniden başlat.)

Oluşturulan asset'ler (sadece kişisel klasöre, oyunun geri kalanına dokunmaz):
    /Game/Developers/Selim/VFX/Materials/M_Jelly
    /Game/Developers/Selim/VFX/Materials/MI_Jelly_Player
    /Game/Developers/Selim/VFX/Materials/MI_Jelly_Projectile
    /Game/Developers/Selim/VFX/Materials/MI_Jelly_Shield

Asset'ler zaten varsa script hiçbir şeye dokunmadan durur.
Bilerek baştan oluşturmak istersen OVERWRITE = True yap.
"""

import unreal

ROOT = "/Game/Developers/Selim/VFX/Materials"
MATERIAL_NAME = "M_Jelly"
OVERWRITE = False

# Varsayılan renkler: canlı jöle yeşili. Instance'ta değiştirilebilir.
BASE_COLOR = unreal.LinearColor(0.05, 0.60, 0.20, 1.0)
RIM_COLOR = unreal.LinearColor(0.55, 1.00, 0.65, 1.0)

INSTANCES = {
    "MI_Jelly_Player": {"scalars": {}, "vectors": {}},
    "MI_Jelly_Projectile": {
        "scalars": {"RimGlow": 3.0, "OpacityCenter": 0.6, "WobbleAmount": 1.0},
        "vectors": {},
    },
    "MI_Jelly_Shield": {
        "scalars": {
            "OpacityCenter": 0.08,
            "OpacityEdge": 0.85,
            "RimPower": 4.0,
            "RimGlow": 2.0,
            "WobbleAmount": 0.5,
            "RefractionAmount": 1.05,
        },
        "vectors": {},
    },
}

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
MP = unreal.MaterialProperty

warnings = []


def log(msg):
    unreal.log("[Jelly] " + msg)


def warn(msg):
    warnings.append(msg)
    unreal.log_warning("[Jelly] " + msg)


def enum_value(enum_name, member):
    """Motor sürümüne göre enum yoksa script çökmesin."""
    try:
        return getattr(getattr(unreal, enum_name), member)
    except AttributeError:
        warn(f"{enum_name}.{member} bu motor sürümünde yok, atlandı.")
        return None


def try_set(obj, prop, value):
    if value is None:
        return False
    try:
        obj.set_editor_property(prop, value)
        return True
    except Exception as e:  # noqa: BLE001
        warn(f"'{prop}' ayarlanamadı: {e}")
        return False


def asset_path(name):
    return f"{ROOT}/{name}"


# ---------------------------------------------------------------------------
# Hazırlık: mevcut asset kontrolü
# ---------------------------------------------------------------------------

def prepare():
    all_names = list(INSTANCES.keys()) + [MATERIAL_NAME]
    existing = [n for n in all_names if eal.does_asset_exist(asset_path(n))]
    if existing and not OVERWRITE:
        raise RuntimeError(
            "Bu asset'ler zaten var, hiçbir şey değiştirilmedi: "
            + ", ".join(existing)
            + ". Baştan oluşturmak için script'te OVERWRITE = True yap."
        )
    # Önce instance'lar silinir, çünkü materyale referans veriyorlar.
    for n in all_names:
        if n in existing:
            eal.delete_asset(asset_path(n))
            log(f"Silindi (OVERWRITE): {n}")
    eal.make_directory(ROOT)


# ---------------------------------------------------------------------------
# Master materyal
# ---------------------------------------------------------------------------

def build_material():
    mat = asset_tools.create_asset(
        MATERIAL_NAME, ROOT, unreal.Material, unreal.MaterialFactoryNew()
    )
    if mat is None:
        raise RuntimeError("M_Jelly oluşturulamadı.")

    # Projede Substrate açık. Factory varsayılan bir Substrate Slab node'u
    # eklemiş olabilir; Front Material bağlıysa klasik pinler yok sayılır.
    # Temizleyip klasik pinleri kullanıyoruz, motor bunları otomatik çevirir.
    mel.delete_all_material_expressions(mat)

    # --- Materyal ayarları ---
    try_set(mat, "blend_mode", enum_value("BlendMode", "BLEND_TRANSLUCENT"))
    try_set(
        mat,
        "translucency_lighting_mode",
        enum_value("TranslucencyLightingMode", "TLM_SURFACE_PER_PIXEL_LIGHTING"),
    )
    try_set(mat, "refraction_method", enum_value("RefractionMode", "RM_PIXEL_NORMAL_OFFSET"))
    try_set(mat, "two_sided", False)
    try_set(mat, "used_with_skeletal_mesh", True)

    # --- Yardımcılar ---
    def node(cls, x, y, **props):
        e = mel.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            try_set(e, k, v)
        return e

    def scalar(name, value, x, y, group):
        return node(
            unreal.MaterialExpressionScalarParameter, x, y,
            parameter_name=name, default_value=value, group=group,
        )

    def vector(name, value, x, y, group):
        return node(
            unreal.MaterialExpressionVectorParameter, x, y,
            parameter_name=name, default_value=value, group=group,
        )

    def link(src, dst, dst_input="", src_output=""):
        if not mel.connect_material_expressions(src, src_output, dst, dst_input):
            warn(f"Bağlantı kurulamadı: {src.get_name()} -> {dst.get_name()}.{dst_input}")

    def to_pin(src, prop, src_output=""):
        if not mel.connect_material_property(src, src_output, prop):
            warn(f"Pin bağlantısı kurulamadı: {src.get_name()} -> {prop}")

    # --- Parametreler ---
    p_base = vector("BaseColor", BASE_COLOR, -1400, -400, "1 Color")
    p_rim = vector("RimColor", RIM_COLOR, -1400, -200, "1 Color")
    p_rim_power = scalar("RimPower", 3.0, -1400, 0, "2 Rim")
    p_rim_glow = scalar("RimGlow", 1.0, -1400, 100, "2 Rim")
    p_op_center = scalar("OpacityCenter", 0.4, -1400, 250, "3 Opacity")
    p_op_edge = scalar("OpacityEdge", 0.9, -1400, 350, "3 Opacity")
    p_rough = scalar("Roughness", 0.08, -1400, 500, "4 Surface")
    p_refr = scalar("RefractionAmount", 1.2, -1400, 600, "4 Surface")
    p_n_strength = scalar("NormalStrength", 0.15, -1400, 750, "5 Surface Noise")
    p_n_scale = scalar("NoiseScale", 0.02, -1400, 850, "5 Surface Noise")
    p_n_speed = scalar("NoiseSpeed", 0.3, -1400, 950, "5 Surface Noise")
    p_w_amount = scalar("WobbleAmount", 2.0, -1400, 1100, "6 Wobble")
    p_w_speed = scalar("WobbleSpeed", 3.0, -1400, 1200, "6 Wobble")
    p_w_freq = scalar("WobbleFreq", 0.05, -1400, 1300, "6 Wobble")

    # --- Fresnel: her şeyin temeli ---
    fresnel = node(unreal.MaterialExpressionFresnel, -1000, 0, base_reflect_fraction=0.04)
    link(p_rim_power, fresnel, "ExponentIn")

    # Base Color = Lerp(BaseColor, RimColor, F)
    lerp_color = node(unreal.MaterialExpressionLinearInterpolate, -600, -300)
    link(p_base, lerp_color, "A")
    link(p_rim, lerp_color, "B")
    link(fresnel, lerp_color, "Alpha")
    to_pin(lerp_color, MP.MP_BASE_COLOR)

    # Emissive = RimColor * F * RimGlow
    mul_rim = node(unreal.MaterialExpressionMultiply, -800, -100)
    link(p_rim, mul_rim, "A")
    link(fresnel, mul_rim, "B")
    mul_glow = node(unreal.MaterialExpressionMultiply, -600, -100)
    link(mul_rim, mul_glow, "A")
    link(p_rim_glow, mul_glow, "B")
    to_pin(mul_glow, MP.MP_EMISSIVE_COLOR)

    # Opacity = Lerp(OpacityCenter, OpacityEdge, F)
    lerp_op = node(unreal.MaterialExpressionLinearInterpolate, -600, 250)
    link(p_op_center, lerp_op, "A")
    link(p_op_edge, lerp_op, "B")
    link(fresnel, lerp_op, "Alpha")
    to_pin(lerp_op, MP.MP_OPACITY)

    # Yüzey: ıslak ve parlak
    to_pin(p_rough, MP.MP_ROUGHNESS)
    spec = node(unreal.MaterialExpressionConstant, -600, 450, r=1.0)
    to_pin(spec, MP.MP_SPECULAR)
    to_pin(p_refr, MP.MP_REFRACTION)

    # --- Nesneye göre yerel pozisyon (karakter yürürken desen kaymasın) ---
    world_pos = node(
        unreal.MaterialExpressionWorldPosition, -1400, 1450,
        world_position_shader_offset=enum_value(
            "WorldPositionIncludedOffsets", "WPT_EXCLUDE_ALL_SHADER_OFFSETS"
        ),
    )
    obj_pos = node(unreal.MaterialExpressionObjectPositionWS, -1400, 1550)
    local_pos = node(unreal.MaterialExpressionSubtract, -1150, 1500)
    link(world_pos, local_pos, "A")
    link(obj_pos, local_pos, "B")

    time = node(unreal.MaterialExpressionTime, -1150, 1650)

    # --- Normal: dokusuz, prosedürel yüzey dalgalanması ---
    n_scaled = node(unreal.MaterialExpressionMultiply, -950, 800)
    link(local_pos, n_scaled, "A")
    link(p_n_scale, n_scaled, "B")
    n_time = node(unreal.MaterialExpressionMultiply, -950, 950)
    link(time, n_time, "A")
    link(p_n_speed, n_time, "B")
    n_pos = node(unreal.MaterialExpressionAdd, -800, 850)
    link(n_scaled, n_pos, "A")
    link(n_time, n_pos, "B")
    noise = node(
        unreal.MaterialExpressionVectorNoise, -650, 850,
        noise_function=enum_value("VectorNoiseFunction", "VNF_GRADIENT_ALU"),
    )
    link(n_pos, noise, "Position")
    mask_rg = node(unreal.MaterialExpressionComponentMask, -500, 850, r=True, g=True, b=False, a=False)
    link(noise, mask_rg)
    n_strength = node(unreal.MaterialExpressionMultiply, -380, 850)
    link(mask_rg, n_strength, "A")
    link(p_n_strength, n_strength, "B")
    one = node(unreal.MaterialExpressionConstant, -380, 950, r=1.0)
    append = node(unreal.MaterialExpressionAppendVector, -250, 850)
    link(n_strength, append, "A")
    link(one, append, "B")
    normalize = node(unreal.MaterialExpressionNormalize, -120, 850)
    link(append, normalize)
    to_pin(normalize, MP.MP_NORMAL)

    # --- World Position Offset: jöle titremesi ---
    # sin(Time * WobbleSpeed + LocalZ * WobbleFreq) * WobbleAmount * VertexNormal
    mask_z = node(unreal.MaterialExpressionComponentMask, -950, 1500, r=False, g=False, b=True, a=False)
    link(local_pos, mask_z)
    z_freq = node(unreal.MaterialExpressionMultiply, -800, 1500)
    link(mask_z, z_freq, "A")
    link(p_w_freq, z_freq, "B")
    t_speed = node(unreal.MaterialExpressionMultiply, -800, 1650)
    link(time, t_speed, "A")
    link(p_w_speed, t_speed, "B")
    phase = node(unreal.MaterialExpressionAdd, -650, 1550)
    link(t_speed, phase, "A")
    link(z_freq, phase, "B")
    sine = node(unreal.MaterialExpressionSine, -500, 1550)
    link(phase, sine)
    amp = node(unreal.MaterialExpressionMultiply, -380, 1550)
    link(sine, amp, "A")
    link(p_w_amount, amp, "B")
    vnormal = node(unreal.MaterialExpressionVertexNormalWS, -380, 1700)
    wpo = node(unreal.MaterialExpressionMultiply, -220, 1600)
    link(amp, wpo, "A")
    link(vnormal, wpo, "B")
    to_pin(wpo, MP.MP_WORLD_POSITION_OFFSET)

    try:
        mel.layout_material_expressions(mat)
    except Exception:  # noqa: BLE001
        pass  # sadece görsel düzen, önemli değil

    mel.recompile_material(mat)
    eal.save_asset(asset_path(MATERIAL_NAME), only_if_is_dirty=False)
    log(f"Oluşturuldu: {asset_path(MATERIAL_NAME)}")
    return mat


# ---------------------------------------------------------------------------
# Material Instance'lar
# ---------------------------------------------------------------------------

def build_instances(parent):
    for name, params in INSTANCES.items():
        mi = asset_tools.create_asset(
            name, ROOT, unreal.MaterialInstanceConstant,
            unreal.MaterialInstanceConstantFactoryNew(),
        )
        if mi is None:
            warn(f"{name} oluşturulamadı.")
            continue
        mel.set_material_instance_parent(mi, parent)
        for p, v in params["scalars"].items():
            mel.set_material_instance_scalar_parameter_value(mi, p, v)
        for p, v in params["vectors"].items():
            mel.set_material_instance_vector_parameter_value(mi, p, v)
        mel.update_material_instance(mi)
        eal.save_asset(asset_path(name), only_if_is_dirty=False)
        log(f"Oluşturuldu: {asset_path(name)}")


def main():
    try:
        prepare()
        mat = build_material()
        build_instances(mat)
    except Exception as e:  # noqa: BLE001
        unreal.log_error(f"[Jelly] {e}")
        unreal.EditorDialog.show_message(
            "Jelly materyali", f"İşlem durdu:\n\n{e}", unreal.AppMsgType.OK
        )
        return

    msg = f"M_Jelly ve {len(INSTANCES)} Material Instance oluşturuldu:\n{ROOT}"
    if warnings:
        msg += "\n\nUyarılar (Output Log'da da var):\n- " + "\n- ".join(warnings)
    unreal.EditorDialog.show_message("Jelly materyali", msg, unreal.AppMsgType.OK)


main()
