# GUÍA DE INSTALACIÓN — María Asistente Legal IA
## Guía completa paso a paso para el Dr. Carugati

Esta guía está escrita para que pueda instalar a María sin conocimientos técnicos.
Siga cada paso en orden. Si tiene dudas, consúlteme en nuestro chat de Claude.

---

## ANTES DE EMPEZAR

Necesita tener:
- Una computadora con acceso a internet
- Un celular con Telegram instalado
- Una tarjeta de débito Visa/Mastercard internacional (Brubank, Ualá, etc.)
- Unos 30 minutos de tiempo

---

## PASO 1: Crear el bot en Telegram (3 minutos)

1. Abra **Telegram** en su celular o computadora
2. En el buscador, busque **@BotFather** (tiene una tilde azul de verificación)
3. Tóquelo y presione **Iniciar** o escriba `/start`
4. Escriba: `/newbot`
5. BotFather le preguntará un nombre. Escriba: `María - Asistente Legal`
6. Le pedirá un username. Escriba: `DrCarugatiLegalBot` (si está ocupado, pruebe variantes como `MariaLegalMdPBot`)
7. BotFather le dará un **token** (una cadena larga como `7977913810:AAE9V...`)
8. **COPIE ese token y guárdelo** en la app de Notas de su celular o en un archivo privado

> ⚠️ NUNCA comparta el token por chat, email ni WhatsApp.

---

## PASO 2: Obtener su Telegram User ID (1 minuto)

Esto es para que María SOLO le responda a usted y a nadie más.

1. En Telegram, busque **@userinfobot**
2. Envíele cualquier mensaje (ej: "hola")
3. Le responderá con su información. Busque donde dice **Id:** seguido de un número (ej: `123456789`)
4. **Guarde ese número** junto con el token del paso anterior

---

## PASO 3: Crear cuenta en Anthropic (5 minutos)

1. Abra su navegador y vaya a: **console.anthropic.com**
2. Haga clic en **Sign Up** (Registrarse)
3. Regístrese con su email
4. Una vez adentro, vaya a **Settings → API Keys** (en el menú de la izquierda)
5. Haga clic en **Create Key**
6. Póngale de nombre: `Maria Bot`
7. **Copie la key** (empieza con `sk-ant-...`) y guárdela en el mismo lugar seguro
8. Vaya a **Settings → Billing** (Facturación)
9. Haga clic en **Buy credits** (Comprar créditos)
10. Cargue **USD 5** con su tarjeta de débito internacional
11. Listo — esos USD 5 le alcanzarán para varias semanas de prueba

> ⚠️ NUNCA comparta la API key. Guárdela como si fuera una contraseña.

---

## PASO 4: (Opcional) Crear cuenta de Google AI Studio (3 minutos)

Esto le da acceso al modelo Gemini gratis, como respaldo si quiere ahorrar créditos de Claude.

1. Vaya a: **aistudio.google.com**
2. Inicie sesión con su cuenta de Google (Gmail)
3. Vaya a **Get API Key** → **Create API Key**
4. **Copie la key** y guárdela

---

## PASO 5: Desplegar en Railway (10 minutos)

Railway es el servicio que va a mantener a María encendida 24/7.

### 5.1 Crear cuenta en Railway
1. Vaya a: **railway.app**
2. Haga clic en **Login** → **Login with GitHub**
3. Si no tiene GitHub, regístrese primero en **github.com** (es gratis, solo email y contraseña)
4. Autorice Railway a acceder a su cuenta de GitHub

### 5.2 Crear el proyecto
1. En Railway, haga clic en **New Project** → **Deploy from GitHub repo**
2. Si es la primera vez, Railway le pedirá autorizar acceso a sus repos
3. Por ahora, elija **Empty Project** (Proyecto vacío)

### 5.3 Subir el código
Hay dos formas. La más fácil:

**Opción A — Desde GitHub (recomendada):**
1. Vaya a **github.com** y haga clic en **New Repository**
2. Nombre: `maria-bot`, Privacy: **Private**
3. Suba todos los archivos del paquete que le di
4. Vuelva a Railway → **New** → **GitHub Repo** → seleccione `maria-bot`

**Opción B — Subir directo a Railway:**
1. En Railway, en su proyecto, haga clic en **New Service** → **Empty Service**
2. Vaya a **Settings → Source** y siga las instrucciones para conectar el repo

### 5.4 Configurar las variables de entorno (MUY IMPORTANTE)
1. En Railway, haga clic en su servicio
2. Vaya a la pestaña **Variables**
3. Agregue las siguientes variables una por una:

| Variable | Valor |
|----------|-------|
| `TELEGRAM_TOKEN` | El token de BotFather (Paso 1) |
| `TELEGRAM_USER_ID` | Su User ID numérico (Paso 2) |
| `ANTHROPIC_API_KEY` | La API key de Anthropic (Paso 3) |
| `GOOGLE_AI_API_KEY` | La key de Google AI Studio (Paso 4, opcional) |
| `DEFAULT_MODEL` | `claude` |
| `MAX_MONTHLY_SPEND` | `50` |
| `PROACTIVITY_LEVEL` | `alta` |

4. Haga clic en **Deploy** (Desplegar)

### 5.5 Verificar que funciona
1. Espere 1-2 minutos a que Railway instale todo
2. En la pestaña **Deployments**, debería ver un estado verde que dice **Active**
3. Abra Telegram y busque su bot por el username que eligió
4. Escriba `/start`
5. María debería saludarlo

> Si algo falla, revise la pestaña **Logs** en Railway para ver el error.

---

## PASO 6: Primeras pruebas

Una vez que María responda en Telegram, pruebe estos comandos:

- `/start` — Bienvenida y menú
- `/ayuda` — Ver todos los comandos
- `/modelo` — Ver qué modelo de IA está usando
- Escriba: "María, ¿cuál es el plazo para contestar una demanda ordinaria en PBA?"
- Escriba: "Redactame un escrito de contestación de demanda en el expediente López c/ García, Juzgado Civil 2 de Mar del Plata"
- `/voz Explicame brevemente la responsabilidad objetiva del art. 1757 CCyCN` (responde con audio)
- `/aprender El Juzgado Civil 3 de MdP tiene criterio amplio en daños punitivos`
- `/negocio ¿Qué áreas del derecho son más rentables en Mar del Plata?`

---

## CÓMO ACTIVAR WHATSAPP (Opcional)

WhatsApp funciona como canal adicional SOLO para usted (María nunca contacta a terceros).

1. En Railway, agregue estas variables:
   - `WHATSAPP_ENABLED` = `true`
   - `WHATSAPP_TARGET_NUMBER` = su número con código de país (ej: `5492235551234`)
2. Reinstale las dependencias opcionales (Railway lo hace automáticamente)
3. En los logs de Railway, aparecerá un código QR
4. Escanéelo con WhatsApp (como cuando vincula WhatsApp Web)
5. Una vez conectado, puede hablarle a María también por WhatsApp

> Nota: WhatsApp Web solo permite una sesión activa. Si usa WhatsApp Web en la computadora,
> puede interferir. Telegram es siempre más confiable para el bot.

---

## MANTENIMIENTO

### Controlar gastos
- Escriba `/modelo` para ver cuánto lleva gastado en el mes
- Si quiere ahorrar, cambie a modelo gratuito: `/modelo gemini`
- Para tareas importantes, vuelva a Claude: `/modelo claude`

### Actualizar feriados judiciales
- Al comienzo de cada año, será necesario actualizar los feriados y las ferias judiciales
- Me consulta y lo hacemos juntos

### Si María se cae
- Vaya a Railway → su proyecto → **Deployments** → **Redeploy**
- Si persiste, revise los logs y consúlteme

---

## ESTRUCTURA DE ARCHIVOS

```
maria-bot/
├── bot.js                    ← Archivo principal
├── maria-prompt.md           ← Personalidad y reglas de María
├── package.json              ← Dependencias
├── .env.example              ← Plantilla de variables (NO usar en producción)
├── railway.json              ← Configuración de Railway
├── Procfile                  ← Instrucción de inicio
├── modules/
│   ├── ai-models.js          ← Soporte multi-modelo (Claude, Gemini, Llama, Mistral)
│   ├── conversations.js      ← Historial y aprendizajes
│   ├── messaging.js          ← Telegram + WhatsApp + Voz
│   ├── judicial-calendar.js  ← Cálculo de días hábiles PBA
│   ├── scheduler.js          ← Alertas y tareas automáticas
│   └── database.js           ← Base de datos (Supabase o JSON local)
└── data/                     ← Se crea automáticamente
    ├── learnings.json         ← Lo que María aprende de usted
    ├── expedientes.json       ← Expedientes registrados
    └── plazos.json            ← Plazos cargados
```

---

## RESUMEN DE SEGURIDAD

✅ María SOLO se comunica con usted (Dr. Carugati)
✅ NUNCA contacta a terceros sin su autorización expresa
✅ NUNCA accede a billeteras, tarjetas ni cuentas bancarias
✅ NUNCA firma ni suscribe documentos en su nombre
✅ Las credenciales están cifradas en Railway (variables de entorno)
✅ El bot solo responde a su Telegram User ID
✅ El gasto mensual tiene un tope configurable
✅ Si se agotan los créditos, María cambia a modelo gratuito automáticamente

---

## ¿PROBLEMAS?

Consúlteme en nuestro chat de Claude. Puedo ayudarlo a diagnosticar cualquier error
leyendo los logs de Railway.

---

*Guía preparada por Claude para el Dr. Sergio Damián Carugati — Febrero 2026*
