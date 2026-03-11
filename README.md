# LexOS

LexOS es un escritorio jurídico liviano para abogados de Argentina, orientado a Provincia de Buenos Aires y CABA, ejecutable como app web y como app desktop instalable (Windows/macOS) con Tauri.

## Stack
- React + TypeScript + Vite
- Tailwind CSS
- React Router
- Zustand
- SQLite local con `tauri-plugin-sql` (y fallback desacoplado por repositorios)
- TipTap
- react-hook-form + zod
- date-fns
- lucide-react

## Estructura del proyecto
```text
src/
  app/
  components/
  features/
    dashboard/
    portales/
    expedientes/
    editor/
    calendario/
    calculadora/
    asistente-ia/
    firma-digital/
    conectividad/
    ajustes/
  db/
    sql/
  lib/
  repositories/
  services/
  store/
  styles/
  types/
src-tauri/
  src/
  tauri.conf.json
scripts/
```

## Módulos implementados
- Splash de inicio y redirección al dashboard.
- Dashboard con accesos rápidos, recientes, vencimientos y estado de conexión.
- Portales jurídicos precargados + portales personalizados.
- Gestor de expedientes con alta/baja/búsqueda.
- Editor de escritos con TipTap, plantillas y guardado local.
- Calendario/plazos con eventos persistidos.
- Calculadora rápida.
- Asistente IA con capa de adapter/service y modo mock.
- Firma digital simulada (base para integración real futura).
- Conectividad con capacidades reales del entorno.
- Ajustes persistentes.

## Persistencia y SQLite
- El esquema SQLite está en `src/db/sql/schema.sql`.
- Al iniciar en Tauri, LexOS ejecuta la inicialización de tablas automáticamente.
- En modo web puro (sin runtime Tauri), la app usa fallback local encapsulado por repositorios.

## Requisitos para instalar en PC

### Windows 10/11
1. Node.js LTS (18+).
2. Rust toolchain (`rustup`).
3. Visual Studio Build Tools con C++.

### macOS
1. Node.js LTS (18+).
2. Rust toolchain (`rustup`).
3. Xcode Command Line Tools (`xcode-select --install`).

## Arranque rápido
```bash
npm install
npm run dev
```

## Ejecutar como desktop (desarrollo)
```bash
npm run tauri:dev
```

## Generar instaladores

### Windows (.msi)
```bash
npm run desktop:build:windows
```
Salida esperada:
- `src-tauri/target/x86_64-pc-windows-msvc/release/bundle/msi/*.msi`

### macOS (.app/.dmg)
```bash
npm run desktop:build:macos
```
Salida esperada:
- `src-tauri/target/universal-apple-darwin/release/bundle/dmg/*.dmg`
- `src-tauri/target/universal-apple-darwin/release/bundle/macos/*.app`

## Scripts de ayuda
- `npm run setup:windows`
- `npm run setup:macos`

## Estado real vs mock
- **Real funcional:** UI, navegación, formularios, store, persistencia local, shell Tauri.
- **Mock:** respuestas de IA y flujo de firma digital.

## Próximos pasos para producción
- Implementar repositorios SQL completos (lectura/escritura directa en SQLite).
- Integrar proveedores reales de IA (OpenAI/Anthropic/Gemini/Ollama).
- Integrar firma digital PDF/certificados.
- Añadir tests unitarios/e2e y pipeline CI/CD.
