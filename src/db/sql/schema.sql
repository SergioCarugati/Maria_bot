CREATE TABLE IF NOT EXISTS case_files (
  id TEXT PRIMARY KEY,
  caratula TEXT NOT NULL,
  numero TEXT NOT NULL,
  jurisdiccion TEXT NOT NULL,
  fuero TEXT NOT NULL,
  juzgado TEXT NOT NULL,
  cliente TEXT NOT NULL,
  contraparte TEXT NOT NULL,
  estado TEXT NOT NULL,
  fecha_inicio TEXT NOT NULL,
  proximo_vencimiento TEXT NOT NULL,
  observaciones TEXT NOT NULL,
  etiquetas TEXT NOT NULL,
  prioridad TEXT NOT NULL,
  favorito INTEGER NOT NULL DEFAULT 0,
  creado_en TEXT NOT NULL,
  actualizado_en TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS calendar_events (
  id TEXT PRIMARY KEY,
  titulo TEXT NOT NULL,
  fecha TEXT NOT NULL,
  detalle TEXT NOT NULL,
  expediente_id TEXT
);

CREATE TABLE IF NOT EXISTS portals (
  id TEXT PRIMARY KEY,
  name TEXT NOT NULL,
  url TEXT NOT NULL,
  icon TEXT NOT NULL,
  favorite INTEGER NOT NULL DEFAULT 0,
  built_in INTEGER NOT NULL DEFAULT 0,
  sort_order INTEGER NOT NULL
);

CREATE TABLE IF NOT EXISTS app_settings (
  id INTEGER PRIMARY KEY CHECK (id = 1),
  theme TEXT NOT NULL,
  ui_scale TEXT NOT NULL,
  studio_name TEXT NOT NULL,
  professional_name TEXT NOT NULL,
  preferred_editor_font TEXT NOT NULL,
  quick_access TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS ai_history (
  id TEXT PRIMARY KEY,
  provider TEXT NOT NULL,
  prompt TEXT NOT NULL,
  response TEXT NOT NULL,
  created_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS drafts (
  id TEXT PRIMARY KEY,
  title TEXT NOT NULL,
  content TEXT NOT NULL,
  updated_at TEXT NOT NULL
);
