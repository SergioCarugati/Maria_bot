class JudicialCalendar {
  getFeriados(year) {
    const fijos = [
      `${year}-01-01`,`${year}-03-24`,`${year}-04-02`,`${year}-05-01`,
      `${year}-05-25`,`${year}-06-20`,`${year}-07-09`,`${year}-08-17`,
      `${year}-10-12`,`${year}-11-20`,`${year}-12-08`,`${year}-12-25`,
    ];
    const judicialesPBA = [`${year}-08-29`, `${year}-11-22`];
    // Feria invierno (ajustar según acordada SCBA anual)
    const feriaInv = [];
    for (let d = 1; d <= 15; d++) feriaInv.push(`${year}-07-${String(d).padStart(2,'0')}`);
    // Feria verano
    const feriaVer = [];
    for (let d = 1; d <= 31; d++) feriaVer.push(`${year}-01-${String(d).padStart(2,'0')}`);

    return new Set([...fijos, ...judicialesPBA, ...feriaInv, ...feriaVer]);
  }

  isBusinessDay(date) {
    const day = date.getDay();
    if (day === 0 || day === 6) return false;
    const str = date.toISOString().split('T')[0];
    return !this.getFeriados(date.getFullYear()).has(str);
  }

  addBusinessDays(start, days) {
    let cur = new Date(start);
    let added = 0;
    while (added < days) { cur.setDate(cur.getDate() + 1); if (this.isBusinessDay(cur)) added++; }
    return cur;
  }

  formatDate(date) {
    const d = ['domingo','lunes','martes','miércoles','jueves','viernes','sábado'];
    const m = ['enero','febrero','marzo','abril','mayo','junio','julio','agosto','septiembre','octubre','noviembre','diciembre'];
    return `${d[date.getDay()]} ${date.getDate()} de ${m[date.getMonth()]} de ${date.getFullYear()}`;
  }
}

module.exports = JudicialCalendar;
