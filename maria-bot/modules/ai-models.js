const Anthropic = require('@anthropic-ai/sdk');

class AIModelManager {
  constructor(config) {
    this.config = config;
    this.currentModel = config.defaultModel;
    this.anthropic = config.anthropicApiKey ? new Anthropic({ apiKey: config.anthropicApiKey }) : null;
    this.monthlySpend = 0;
    this.lastResetMonth = new Date().getMonth();
  }

  setModel(name) {
    const valid = ['claude', 'gemini', 'llama', 'mistral'];
    if (valid.includes(name.toLowerCase())) { this.currentModel = name.toLowerCase(); return true; }
    return false;
  }

  getModelName() {
    const names = { claude: 'Claude Sonnet 4.5', gemini: 'Gemini 2.0 Flash', llama: 'Llama 3.3 70B', mistral: 'Mistral Large' };
    return names[this.currentModel] || this.currentModel;
  }

  checkBudget() {
    const m = new Date().getMonth();
    if (m !== this.lastResetMonth) { this.monthlySpend = 0; this.lastResetMonth = m; }
    return this.monthlySpend < this.config.maxMonthlySpend;
  }

  async sendMessage(messages, systemPrompt) {
    this.checkBudget();
    switch (this.currentModel) {
      case 'claude': return this.sendClaude(messages, systemPrompt);
      case 'gemini': return this.sendGemini(messages, systemPrompt);
      case 'llama': return this.sendGroq(messages, systemPrompt);
      case 'mistral': return this.sendMistral(messages, systemPrompt);
      default: return this.sendClaude(messages, systemPrompt);
    }
  }

  async sendClaude(messages, systemPrompt) {
    if (!this.anthropic) throw new Error('API key de Anthropic no configurada');
    if (!this.checkBudget()) throw new Error('LIMITE_GASTO');
    const r = await this.anthropic.messages.create({
      model: 'claude-sonnet-4-20250514', max_tokens: 8192, system: systemPrompt, messages
    });
    const inp = r.usage?.input_tokens || 0;
    const out = r.usage?.output_tokens || 0;
    this.monthlySpend += (inp * 0.003 + out * 0.015) / 1000;
    return r.content[0].text;
  }

  async sendGemini(messages, systemPrompt) {
    if (!this.config.googleApiKey) throw new Error('API key de Google no configurada');
    const parts = messages.map(m => ({ role: m.role === 'assistant' ? 'model' : 'user', parts: [{ text: m.content }] }));
    const r = await fetch(
      `https://generativelanguage.googleapis.com/v1beta/models/gemini-2.0-flash:generateContent?key=${this.config.googleApiKey}`,
      { method: 'POST', headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ system_instruction: { parts: [{ text: systemPrompt }] }, contents: parts, generationConfig: { maxOutputTokens: 8192 } }) }
    );
    const d = await r.json();
    if (d.candidates?.[0]) return d.candidates[0].content.parts[0].text;
    throw new Error('Error Gemini');
  }

  async sendGroq(messages, systemPrompt) {
    if (!this.config.groqApiKey) throw new Error('API key de Groq no configurada');
    const r = await fetch('https://api.groq.com/openai/v1/chat/completions', {
      method: 'POST', headers: { 'Content-Type': 'application/json', 'Authorization': `Bearer ${this.config.groqApiKey}` },
      body: JSON.stringify({ model: 'llama-3.3-70b-versatile', messages: [{ role: 'system', content: systemPrompt }, ...messages], max_tokens: 8192 })
    });
    const d = await r.json();
    if (d.choices?.[0]) return d.choices[0].message.content;
    throw new Error('Error Groq');
  }

  async sendMistral(messages, systemPrompt) {
    if (!this.config.mistralApiKey) throw new Error('API key de Mistral no configurada');
    const r = await fetch('https://api.mistral.ai/v1/chat/completions', {
      method: 'POST', headers: { 'Content-Type': 'application/json', 'Authorization': `Bearer ${this.config.mistralApiKey}` },
      body: JSON.stringify({ model: 'mistral-large-latest', messages: [{ role: 'system', content: systemPrompt }, ...messages], max_tokens: 8192 })
    });
    const d = await r.json();
    if (d.choices?.[0]) return d.choices[0].message.content;
    throw new Error('Error Mistral');
  }
}

module.exports = AIModelManager;
