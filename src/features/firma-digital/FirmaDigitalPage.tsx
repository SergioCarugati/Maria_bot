const docs = [
  { id: '1', nombre: 'Escrito de contestación', estado: 'listo para firmar' },
  { id: '2', nombre: 'Poder judicial', estado: 'borrador' },
  { id: '3', nombre: 'Acompaño documental', estado: 'firmado' }
];

export function FirmaDigitalPage() {
  return <section className="card"><p className="mb-3 text-sm text-amber-700">Base preparada para futura integración real con firma PDF/certificados.</p><ul className="space-y-2">{docs.map((d)=><li key={d.id} className="flex justify-between rounded-lg bg-slate-50 p-2"><span>{d.nombre}</span><span className="text-xs capitalize">{d.estado}</span></li>)}</ul></section>;
}
