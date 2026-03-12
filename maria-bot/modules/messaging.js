const TelegramBot = require('node-telegram-bot-api');
const fs = require('fs');

class MessagingPlatform {
  constructor(config) {
    this.config = config;
    this.telegramBot = null;
    this.whatsappClient = null;
  }

  initTelegram() {
    if (!this.config.telegramToken) { console.log('Telegram no configurado.'); return null; }
    this.telegramBot = new TelegramBot(this.config.telegramToken, { polling: true });
    console.log('Bot de Telegram iniciado');
    return this.telegramBot;
  }

  initWhatsApp() {
    if (!this.config.whatsappEnabled) { console.log('WhatsApp no habilitado.'); return null; }
    try {
      const { Client, LocalAuth } = require('whatsapp-web.js');
      const qrcode = require('qrcode-terminal');
      this.whatsappClient = new Client({
        authStrategy: new LocalAuth(),
        puppeteer: { headless: true, args: ['--no-sandbox', '--disable-setuid-sandbox'] }
      });
      this.whatsappClient.on('qr', qr => { console.log('Escaneá el QR con WhatsApp:'); qrcode.generate(qr, { small: true }); });
      this.whatsappClient.on('ready', () => console.log('WhatsApp conectado'));
      this.whatsappClient.on('auth_failure', () => console.error('Error auth WhatsApp'));
      this.whatsappClient.initialize();
      return this.whatsappClient;
    } catch(e) {
      console.log('WhatsApp no disponible (instale whatsapp-web.js):', e.message);
      return null;
    }
  }

  async sendTelegram(chatId, text) {
    if (!this.telegramBot) return;
    const MAX = 4000;
    if (text.length <= MAX) {
      try { await this.telegramBot.sendMessage(chatId, text, { parse_mode: 'Markdown' }); }
      catch(e) { await this.telegramBot.sendMessage(chatId, text); }
      return;
    }
    let rem = text;
    while (rem.length > 0) {
      if (rem.length <= MAX) {
        try { await this.telegramBot.sendMessage(chatId, rem, { parse_mode: 'Markdown' }); }
        catch(e) { await this.telegramBot.sendMessage(chatId, rem); }
        break;
      }
      let cut = rem.lastIndexOf('\n\n', MAX);
      if (cut < MAX / 2) cut = rem.lastIndexOf('\n', MAX);
      if (cut < MAX / 2) cut = rem.lastIndexOf('. ', MAX);
      if (cut < MAX / 2) cut = MAX;
      const part = rem.substring(0, cut + 1);
      try { await this.telegramBot.sendMessage(chatId, part, { parse_mode: 'Markdown' }); }
      catch(e) { await this.telegramBot.sendMessage(chatId, part); }
      rem = rem.substring(cut + 1);
    }
  }

  async sendTelegramVoice(chatId, text) {
    if (!this.telegramBot) return;
    try {
      const { exec } = require('child_process');
      const tmp = `/tmp/maria_voice_${Date.now()}.mp3`;
      const clean = text.replace(/[*_`#\[\]]/g, '').replace(/"/g, '\\"').replace(/\n/g, ' ').substring(0, 3000);
      await new Promise((res, rej) => {
        exec(`edge-tts --voice "es-AR-ElenaNeural" --text "${clean}" --write-media "${tmp}"`,
          (err) => err ? rej(err) : res());
      });
      await this.telegramBot.sendVoice(chatId, tmp);
      try { fs.unlinkSync(tmp); } catch(e) {}
    } catch(e) {
      console.error('Error TTS:', e.message);
      await this.sendTelegram(chatId, '(No se pudo generar audio. Respuesta en texto:)\n\n' + text);
    }
  }

  async sendTelegramDocument(chatId, filePath, caption) {
    if (!this.telegramBot) return;
    await this.telegramBot.sendDocument(chatId, filePath, { caption });
  }

  async sendWhatsApp(number, text) {
    if (!this.whatsappClient) return;
    const id = number.includes('@c.us') ? number : `${number}@c.us`;
    await this.whatsappClient.sendMessage(id, text);
  }

  async sendAlert(text, options = {}) {
    if (this.telegramBot && this.config.telegramUserId) {
      if (options.voice) await this.sendTelegramVoice(this.config.telegramUserId, text);
      else await this.sendTelegram(this.config.telegramUserId, text);
    }
    if (this.whatsappClient && this.config.whatsappTargetNumber) {
      await this.sendWhatsApp(this.config.whatsappTargetNumber, text);
    }
  }
}

module.exports = MessagingPlatform;
