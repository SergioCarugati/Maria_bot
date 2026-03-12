const fs = require('fs');

class Database {
  constructor(config) {
    this.client = null;
    this.config = config;
    if (config.supabaseUrl && config.supabaseKey) {
      try {
        const { createClient } = require('@supabase/supabase-js');
        this.client = createClient(config.supabaseUrl, config.supabaseKey);
      } catch(e) { console.log('Supabase no disponible, usando almacenamiento local.'); }
    }
  }

  async init() {
    if (this.client) console.log('Base de datos Supabase conectada');
    else console.log('Usando almacenamiento local (JSON)');
    try { fs.mkdirSync('./data', { recursive: true }); } catch(e) {}
  }

  async addExpediente(data) {
    if (this.client) {
      const { data: r, error } = await this.client.from('expedientes').insert(data).select();
      if (error) throw error; return r;
    }
    return this._localStore('expedientes', data);
  }

  async getExpedientes() {
    if (this.client) {
      const { data, error } = await this.client.from('expedientes').select('*').order('created_at', { ascending: false });
      if (error) throw error; return data;
    }
    return this._localLoad('expedientes');
  }

  async addPlazo(data) {
    if (this.client) {
      const { data: r, error } = await this.client.from('plazos').insert(data).select();
      if (error) throw error; return r;
    }
    return this._localStore('plazos', data);
  }

  async getPlazosVigentes() {
    const hoy = new Date().toISOString().split('T')[0];
    if (this.client) {
      const { data, error } = await this.client.from('plazos').select('*').gte('fecha_vencimiento', hoy).order('fecha_vencimiento');
      if (error) throw error; return data;
    }
    return this._localLoad('plazos').filter(p => p.fecha_vencimiento >= hoy);
  }

  async getPlazosProximos(dias) {
    const hoy = new Date();
    const limite = new Date(); limite.setDate(limite.getDate() + dias);
    const hoyStr = hoy.toISOString().split('T')[0];
    const limStr = limite.toISOString().split('T')[0];
    if (this.client) {
      const { data, error } = await this.client.from('plazos').select('*').gte('fecha_vencimiento', hoyStr).lte('fecha_vencimiento', limStr).order('fecha_vencimiento');
      if (error) throw error; return data;
    }
    return this._localLoad('plazos').filter(p => p.fecha_vencimiento >= hoyStr && p.fecha_vencimiento <= limStr);
  }

  _localStore(col, data) {
    const f = `./data/${col}.json`;
    let items = []; try { items = JSON.parse(fs.readFileSync(f, 'utf8')); } catch(e) {}
    data.id = Date.now().toString(); data.created_at = new Date().toISOString();
    items.push(data); fs.writeFileSync(f, JSON.stringify(items, null, 2));
    return [data];
  }

  _localLoad(col) {
    try { return JSON.parse(fs.readFileSync(`./data/${col}.json`, 'utf8')); } catch(e) { return []; }
  }
}

module.exports = Database;
