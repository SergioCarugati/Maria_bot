const cron = require('node-cron');

class ProactiveScheduler {
  constructor(messaging, db, judicialCal, config) {
    this.messaging = messaging;
    this.db = db;
    this.judicialCal = judicialCal;
    this.config = config;
    this.level = config.proactivityLevel || 'alta';
  }

  setLevel(l) {
    if (['alta','media','baja'].includes(l)) { this.level = l; return true; }
    return false;
  }

  start() {
    if (this.level === 'baja') { console.log('Proactividad baja: sin tareas programadas.'); return; }

    if (this.level === 'alta') {
      cron.schedule('0 8 * * 1', () => this.resumenSemanal(), { timezone: 'America/Argentina/Buenos_Aires' });
      console.log('Resumen semanal: lunes 8:00 AM');
    }

    cron.schedule('0 8 * * 1-5', () => this.verificarPlazos(), { timezone: 'America/Argentina/Buenos_Aires' });
    console.log('Verificación plazos: L-V 8:00 AM');

    console.log('Scheduler proactivo iniciado (nivel: ' + this.level + ')');
  }

  async resumenSemanal() {
    try {
      const plazos = await this.db.getPlazosProximos(7);
      let msg = 'Buenos días, Dr. Carugati. Su resumen semanal:\n\n';
      if (plazos?.length > 0) {
        msg += 'Plazos de esta semana:\n';
        plazos.forEach(p => {
          const f = new Date(p.fecha_vencimiento);
          msg += '• ' + p.caratula + ': ' + p.tipo_plazo + ' — ' + this.judicialCal.formatDate(f) + '\n';
        });
      } else {
        msg += 'No tiene plazos con vencimiento esta semana.\n';
      }
      msg += '\n¿Necesita que prepare algo?';
      await this.messaging.sendAlert(msg);
    } catch(e) { console.error('Error resumen:', e); }
  }

  async verificarPlazos() {
    try {
      const plazos = await this.db.getPlazosProximos(3);
      if (!plazos?.length) return;
      for (const p of plazos) {
        const f = new Date(p.fecha_vencimiento);
        const diff = Math.ceil((f - new Date()) / 86400000);
        let urg = diff <= 0 ? 'VENCE HOY' : diff === 1 ? 'VENCE MAÑANA' : `Vence en ${diff} días`;
        const msg = `${urg}\n\nDr. Carugati, plazo en ${p.caratula}:\n${p.tipo_plazo}\nVencimiento: ${this.judicialCal.formatDate(f)}\n\n¿Necesita que prepare el escrito?`;
        await this.messaging.sendAlert(msg);
      }
    } catch(e) { console.error('Error plazos:', e); }
  }
}

module.exports = ProactiveScheduler;
