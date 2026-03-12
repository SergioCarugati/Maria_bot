const fs = require('fs');

class ConversationManager {
  constructor() {
    this.histories = new Map();
    this.maxHistory = 30;
    this.learnings = [];
  }

  getHistory(chatId) {
    if (!this.histories.has(chatId)) this.histories.set(chatId, []);
    return this.histories.get(chatId);
  }

  addMessage(chatId, role, content) {
    const h = this.getHistory(chatId);
    h.push({ role, content });
    if (h.length > this.maxHistory) h.splice(1, h.length - this.maxHistory);
  }

  clearHistory(chatId) { this.histories.set(chatId, []); }

  addLearning(text) {
    this.learnings.push({ date: new Date().toISOString(), content: text });
    try { fs.writeFileSync('./data/learnings.json', JSON.stringify(this.learnings, null, 2)); } catch(e) {
      try { fs.mkdirSync('./data', { recursive: true }); fs.writeFileSync('./data/learnings.json', JSON.stringify(this.learnings, null, 2)); } catch(e2) {}
    }
  }

  loadLearnings() {
    try { this.learnings = JSON.parse(fs.readFileSync('./data/learnings.json', 'utf8')); }
    catch(e) { this.learnings = []; }
  }

  getLearningsContext() {
    if (this.learnings.length === 0) return '';
    const recent = this.learnings.slice(-30);
    return '\n\n## Aprendizajes del Dr. Carugati\nEstas son correcciones y enseñanzas previas. Tenelas siempre presentes:\n' +
      recent.map(l => `- ${l.content}`).join('\n');
  }
}

module.exports = ConversationManager;
