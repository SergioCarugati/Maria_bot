// ============================================
// MARÍA - ASISTENTE LEGAL IA - SISTEMA INTEGRAL
// Bot para Dr. Sergio Damián Carugati
// Versión 3.0 - Febrero 2026
// ============================================

const TelegramBot = require('node-telegram-bot-api');
const Anthropic = require('@anthropic-ai/sdk');
const cron = require('node-cron');
const fs = require('fs');
const path = require('path');

// --- CONFIGURACIÓN (variables de entorno) ---
const config = {
  telegramToken: process.env.TELEGRAM_TOKEN,
  telegramUserId: process.env.TELEGRAM_USER_ID,
  whatsappEnabled: process.env.WHATSAPP_ENABLED === 'true',
  whatsappTargetNumber: process.env.WHATSAPP_TARGET_NUMBER || '',
  anthropicApiKey: process.env.ANTHROPIC_API_KEY || '',
  googleApiKey: process.env.GOOGLE_AI_API_KEY || '',
  groqApiKey: process.env.GROQ_API_KEY || '',
  mistralApiKey: process.env.MISTRAL_API_KEY || '',
  defaultModel: process.env.DEFAULT_MODEL || 'claude',
  mevUser: process.env.MEV_USER || '',
  mevPassword: process.env.MEV_PASSWORD || '',
  icloudUser: process.env.ICLOUD_USER || '',
  icloudAppPassword: process.env.ICLOUD_APP_PASSWORD || '',
  supabaseUrl: process.env.SUPABASE_URL || '',
  supabaseKey: process.env.SUPABASE_KEY || '',
  proactivityLevel: process.env.PROACTIVITY_LEVEL || 'alta',
  maxMonthlySpend: parseFloat(process.env.MAX_MONTHLY_SPEND || '50'),
};

if (!config.telegramToken) {
  console.error('ERROR: TELEGRAM_TOKEN es requerido');
  process.exit(1);
}

// --- PROMPT COMPLETO DE MARÍA (ver archivo separado para lectura) ---
const SYSTEM_PROMPT = fs.readFileSync(path.join(__dirname, 'maria-prompt.md'), 'utf8');

// --- Cargar módulos ---
const AIModelManager = require('./modules/ai-models');
const ConversationManager = require('./modules/conversations');
const MessagingPlatform = require('./modules/messaging');
const JudicialCalendar = require('./modules/judicial-calendar');
const ProactiveScheduler = require('./modules/scheduler');
const Database = require('./modules/database');

// --- APLICACIÓN PRINCIPAL ---
class MariaBot {
  constructor() {
    this.ai = new AIModelManager(config);
    this.conversations = new ConversationManager();
    this.messaging = new MessagingPlatform(config);
    this.db = new Database(config);
    this.judicialCal = new JudicialCalendar();
    this.scheduler = null;
  }

  async start() {
    console.log('Iniciando María - Asistente Legal IA...\n');
    this.conversations.loadLearnings();
    await this.db.init();
    const telegramBot = this.messaging.initTelegram();
    if (config.whatsappEnabled) this.messaging.initWhatsApp();

    this.scheduler = new ProactiveScheduler(
      this.messaging, this.db, this.judicialCal, config
    );
    this.scheduler.start();

    if (telegramBot) this.setupTelegramHandlers(telegramBot);
    if (this.messaging.whatsappClient) this.setupWhatsAppHandlers();

    console.log('\nMaría está lista para trabajar.');
    console.log('Modelo activo: ' + this.ai.getModelName());
    console.log('Proactividad: ' + this.scheduler.level);
    console.log('Límite gasto mensual: USD ' + config.maxMonthlySpend);
  }

  isAuthorized(userId) {
    if (!config.telegramUserId) return true;
    return String(userId) === String(config.telegramUserId);
  }

  async processMessage(chatId, userId, text) {
    if (!this.isAuthorized(userId)) {
      return 'Acceso no autorizado. Este bot es de uso privado del Dr. Carugati.';
    }
    const fullPrompt = SYSTEM_PROMPT + this.conversations.getLearningsContext();
    this.conversations.addMessage(chatId, 'user', text);
    const history = this.conversations.getHistory(chatId);

    try {
      const response = await this.ai.sendMessage(history, fullPrompt);
      this.conversations.addMessage(chatId, 'assistant', response);
      return response;
    } catch (error) {
      console.error('Error:', error.message);
      if (error.message === 'LIMITE_GASTO') {
        return 'Dr. Carugati, se alcanzó el límite de gasto mensual (USD ' + config.maxMonthlySpend +
          '). Puede cambiar a modelo gratuito con /modelo gemini o ajustar el límite.';
      }
      if (error.message.includes('credit')) {
        return 'Dr. Carugati, se agotaron los créditos de Anthropic. Recargue en console.anthropic.com o use /modelo gemini';
      }
      // Fallback a Gemini
      if (this.ai.currentModel === 'claude' && config.googleApiKey) {
        try {
          const orig = this.ai.currentModel;
          this.ai.currentModel = 'gemini';
          const resp = await this.ai.sendMessage(history, fullPrompt);
          this.conversations.addMessage(chatId, 'assistant', resp);
          this.ai.currentModel = orig;
          return '[Respuesta via Gemini por error temporal en Claude]\n\n' + resp;
        } catch(e2) { this.ai.currentModel = 'claude'; }
      }
      return 'Dr. Carugati, hubo un error. Intente nuevamente.';
    }
  }

  setupTelegramHandlers(bot) {
    bot.onText(/\/start/, async (msg) => {
      if (!this.isAuthorized(msg.from.id)) return;
      await this.messaging.sendTelegram(msg.chat.id,
        'Buenos días, Dr. Carugati. Soy *María*, su asistente jurídica integral.\n\n' +
        'Estoy preparada para ayudarlo con:\n' +
        '📝 Redacción de escritos judiciales\n' +
        '📚 Consultas de derecho\n' +
        '⚖️ Debate y estrategia legal\n' +
        '🔍 Búsqueda de jurisprudencia\n' +
        '📂 Consulta de expedientes (MEV)\n' +
        '📅 Gestión de plazos\n' +
        '📊 Visión comercial del estudio\n' +
        '🔊 Mensajes de voz\n\n' +
        'Use /ayuda para ver todos los comandos.\n' +
        'Modelo: *' + this.ai.getModelName() + '*\n\n' +
        '¿En qué puedo asistirlo?'
      );
    });

    bot.onText(/\/modelo\s*(.*)/, async (msg, match) => {
      if (!this.isAuthorized(msg.from.id)) return;
      const m = (match[1] || '').trim().toLowerCase();
      if (!m) {
        await this.messaging.sendTelegram(msg.chat.id,
          'Modelo actual: *' + this.ai.getModelName() + '*\n\n' +
          '/modelo claude — Claude Sonnet 4.5 (pago)\n' +
          '/modelo gemini — Gemini 2.0 Flash (gratis)\n' +
          '/modelo llama — Llama 3.3 70B (gratis)\n' +
          '/modelo mistral — Mistral Large (gratis)\n\n' +
          'Gasto del mes: ~USD ' + this.ai.monthlySpend.toFixed(2) + '/' + config.maxMonthlySpend
        );
        return;
      }
      if (this.ai.setModel(m)) {
        await this.messaging.sendTelegram(msg.chat.id, 'Modelo cambiado a: *' + this.ai.getModelName() + '*');
      } else {
        await this.messaging.sendTelegram(msg.chat.id, 'Modelo no reconocido. Use: claude, gemini, llama, o mistral.');
      }
    });

    bot.onText(/\/proactividad\s*(.*)/, async (msg, match) => {
      if (!this.isAuthorized(msg.from.id)) return;
      const n = (match[1] || '').trim().toLowerCase();
      if (!n) {
        await this.messaging.sendTelegram(msg.chat.id,
          'Nivel actual: *' + this.scheduler.level + '*\n\n' +
          '/proactividad alta — Todas las alertas\n' +
          '/proactividad media — Solo plazos y movimientos\n' +
          '/proactividad baja — Solo responde cuando le preguntan'
        );
        return;
      }
      if (this.scheduler.setLevel(n)) {
        await this.messaging.sendTelegram(msg.chat.id, 'Proactividad: *' + n + '*');
      } else {
        await this.messaging.sendTelegram(msg.chat.id, 'Use: alta, media, o baja.');
      }
    });

    bot.onText(/\/nuevo/, async (msg) => {
      if (!this.isAuthorized(msg.from.id)) return;
      this.conversations.clearHistory(msg.chat.id);
      await this.messaging.sendTelegram(msg.chat.id, 'Conversación reiniciada. ¿En qué puedo ayudarlo, Dr. Carugati?');
    });

    bot.onText(/\/voz\s*(.*)/, async (msg, match) => {
      if (!this.isAuthorized(msg.from.id)) return;
      const t = (match[1] || '').trim();
      if (!t) { await this.messaging.sendTelegram(msg.chat.id, 'Use: /voz [consulta]'); return; }
      await this.messaging.sendTelegram(msg.chat.id, '🎙️ Procesando...');
      const resp = await this.processMessage(msg.chat.id, msg.from.id, t);
      await this.messaging.sendTelegramVoice(msg.chat.id, resp);
    });

    bot.onText(/\/aprender\s*(.*)/, async (msg, match) => {
      if (!this.isAuthorized(msg.from.id)) return;
      const l = (match[1] || '').trim();
      if (!l) {
        await this.messaging.sendTelegram(msg.chat.id,
          'Use: /aprender [dato o corrección]\n\n' +
          'Ejemplo: /aprender El Juzgado Civil 3 de MdP es restrictivo en daños punitivos'
        );
        return;
      }
      this.conversations.addLearning(l);
      await this.messaging.sendTelegram(msg.chat.id, 'Aprendido, Dr. Carugati: "' + l + '"');
    });

    bot.onText(/\/plazo/, async (msg) => {
      if (!this.isAuthorized(msg.from.id)) return;
      const r = await this.processMessage(msg.chat.id, msg.from.id,
        'Necesito cargar un nuevo plazo procesal. Preguntame los datos: expediente, carátula, tipo de plazo, cantidad de días, desde cuándo se computa.'
      );
      await this.messaging.sendTelegram(msg.chat.id, r);
    });

    bot.onText(/\/agenda/, async (msg) => {
      if (!this.isAuthorized(msg.from.id)) return;
      try {
        const plazos = await this.db.getPlazosProximos(7);
        if (!plazos || plazos.length === 0) {
          await this.messaging.sendTelegram(msg.chat.id, 'No tiene plazos esta semana, Dr. Carugati.');
          return;
        }
        let m = '📅 *Agenda semanal:*\n\n';
        plazos.forEach(p => {
          const f = new Date(p.fecha_vencimiento);
          const d = Math.ceil((f - new Date()) / 86400000);
          const e = d <= 1 ? '🔴' : d <= 3 ? '🟠' : '🟡';
          m += e + ' *' + p.caratula + '*\n   ' + p.tipo_plazo + ' — ' + this.judicialCal.formatDate(f) + '\n\n';
        });
        await this.messaging.sendTelegram(msg.chat.id, m);
      } catch(e) {
        await this.messaging.sendTelegram(msg.chat.id, 'Error consultando agenda.');
      }
    });

    bot.onText(/\/negocio\s*(.*)/, async (msg, match) => {
      if (!this.isAuthorized(msg.from.id)) return;
      const c = (match[1] || '').trim() ||
        'Analicemos estrategias para hacer crecer mi estudio. Dame ideas sobre captación de clientes, eficiencia y áreas rentables en Mar del Plata.';
      const r = await this.processMessage(msg.chat.id, msg.from.id, c);
      await this.messaging.sendTelegram(msg.chat.id, r);
    });

    bot.onText(/\/buscar\s*(.*)/, async (msg, match) => {
      if (!this.isAuthorized(msg.from.id)) return;
      const t = (match[1] || '').trim();
      if (!t) { await this.messaging.sendTelegram(msg.chat.id, 'Use: /buscar [tema]'); return; }
      const r = await this.processMessage(msg.chat.id, msg.from.id,
        'Buscá jurisprudencia sobre: ' + t + '. Citas completas. Doble chequeo obligatorio.'
      );
      await this.messaging.sendTelegram(msg.chat.id, r);
    });

    bot.onText(/\/expediente\s*(.*)/, async (msg, match) => {
      if (!this.isAuthorized(msg.from.id)) return;
      if (!config.mevUser) {
        await this.messaging.sendTelegram(msg.chat.id, 'MEV no configurada. Disponible en Fase 2.');
        return;
      }
      await this.messaging.sendTelegram(msg.chat.id, 'Módulo MEV en desarrollo — Fase 2.');
    });

    bot.onText(/\/notificaciones/, async (msg) => {
      if (!this.isAuthorized(msg.from.id)) return;
      if (!config.mevUser) {
        await this.messaging.sendTelegram(msg.chat.id, 'MEV no configurada. Disponible en Fase 2.');
        return;
      }
      await this.messaging.sendTelegram(msg.chat.id, 'Módulo MEV en desarrollo — Fase 2.');
    });

    bot.onText(/\/ayuda/, async (msg) => {
      if (!this.isAuthorized(msg.from.id)) return;
      await this.messaging.sendTelegram(msg.chat.id,
        '*Comandos de María:*\n\n' +
        '*Escritos y consultas:*\n' +
        '/escrito — Redactar escrito\n' +
        '/buscar [tema] — Jurisprudencia\n' +
        '/negocio — Análisis comercial\n\n' +
        '*Expedientes:*\n' +
        '/expediente [nro] — Consultar MEV\n' +
        '/notificaciones — Ver pendientes\n\n' +
        '*Plazos:*\n' +
        '/plazo — Cargar plazo\n' +
        '/agenda — Ver semana\n\n' +
        '*Config:*\n' +
        '/modelo — Cambiar IA\n' +
        '/proactividad — Alertas\n' +
        '/aprender — Enseñarle a María\n' +
        '/voz — Respuesta audio\n' +
        '/nuevo — Reiniciar chat\n\n' +
        'Modelo: *' + this.ai.getModelName() + '* | USD ' + this.ai.monthlySpend.toFixed(2)
      );
    });

    // Mensajes de texto general
    bot.on('message', async (msg) => {
      if (!this.isAuthorized(msg.from.id)) return;
      if (!msg.text || msg.text.startsWith('/')) return;
      bot.sendChatAction(msg.chat.id, 'typing');
      const wantsVoice = /respond[eé] por voz|mensaje de voz|audio|hablame/i.test(msg.text);
      const r = await this.processMessage(msg.chat.id, msg.from.id, msg.text);
      if (wantsVoice) {
        await this.messaging.sendTelegramVoice(msg.chat.id, r);
      }
      await this.messaging.sendTelegram(msg.chat.id, r);
    });
  }

  setupWhatsAppHandlers() {
    if (!this.messaging.whatsappClient) return;
    this.messaging.whatsappClient.on('message', async (msg) => {
      if (config.whatsappTargetNumber && !msg.from.includes(config.whatsappTargetNumber)) return;
      const r = await this.processMessage('wa_' + msg.from, msg.from, msg.body);
      await msg.reply(r);
    });
  }
}

const maria = new MariaBot();
maria.start().catch(e => { console.error('Error:', e); process.exit(1); });
process.on('uncaughtException', e => console.error('Error no capturado:', e));
process.on('unhandledRejection', e => console.error('Promesa rechazada:', e));
