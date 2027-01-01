# Configuración central de AutoLevel (Blender)
# Unidades: metros (Blender). 1 unidad = 1 m. Usamos escala de plugin realista.

# --- Render rápido (iteración) ---
RENDER_FAST = {
    "engine": "BLENDER_EEVEE",
    "resolution_x": 1600,
    "resolution_y": 900,
    "samples": 16,
}

RENDER_FINAL = {
    "engine": "CYCLES",
    "resolution_x": 2400,
    "resolution_y": 1350,
    "samples": 96,
}

# --- Panel / chasis ---
PANEL = {
    "width": 0.300,      # 300 mm
    "height_closed": 0.180,
    "height_open": 0.240,  # expandido con Avanzado
    "depth": 0.018,
    "corner_radius": 0.006,
    "ear_width": 0.012,
}

# --- Colores / materiales (base) ---
COLORS = {
    "paint_cream": (0.78, 0.67, 0.48, 1.0),
    "paint_cream_dark": (0.56, 0.46, 0.30, 1.0),
    "metal_dark": (0.12, 0.12, 0.12, 1.0),
    "metal_brushed": (0.55, 0.55, 0.53, 1.0),
    "aluminum": (0.75, 0.75, 0.73, 1.0),
    "bakelite": (0.08, 0.07, 0.07, 1.0),
    "glass": (0.9, 0.95, 1.0, 1.0),
    "screw": (0.70, 0.70, 0.68, 1.0),
    "red_marker": (0.62, 0.12, 0.08, 1.0),
    "led_off": (0.18, 0.06, 0.05, 1.0),
    "led_on": (1.0, 0.25, 0.15, 1.0),
    "cream_text": (0.16, 0.13, 0.10, 1.0),
}

# --- Luces (una sola dirección principal) ---
LIGHT = {
    "key_location": (0.25, -0.35, 0.45),
    "key_energy": 8.0,
    "key_size": 0.25,
    "fill_energy": 0.8,
    "back_energy": 0.4,
}

# --- Cámara ---
CAMERA = {
    "location": (0.0, -0.42, 0.18),
    "rotation_deg": (68, 0, 0),
    "lens": 60,
}
