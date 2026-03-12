type Proveedor = 'ChatGPT' | 'Claude' | 'Gemini' | 'Local LLM';
type Accion = 'redactar' | 'resumir' | 'corregir_estilo' | 'extraer_tareas';

const mockResponses: Record<Accion, (input: string) => string> = {
  redactar: (input) =>
    `[Mock - Redaccion generada]\n\nSr. Juez:\n\nEn relacion a lo solicitado sobre "${input.slice(0, 60)}...", me dirijo a V.S. a fin de manifestar que mi parte solicita se tenga presente lo expuesto y se provea de conformidad.\n\nProveer de conformidad.\nSera justicia.`,
  resumir: (input) =>
    `[Mock - Resumen generado]\n\nEl texto analizado trata sobre: "${input.slice(0, 80)}..."\n\nPuntos principales:\n1. Se identifican las partes intervinientes.\n2. Se describe la pretension principal.\n3. Se fundamenta en derecho aplicable.\n\nConclusiones: Se recomienda revisar plazos procesales vigentes.`,
  corregir_estilo: (input) =>
    `[Mock - Correccion de estilo]\n\n${input}\n\n--- Sugerencias ---\n- Revisar uso de mayusculas en terminos juridicos\n- Verificar concordancia verbal\n- Se sugiere utilizar formato mas formal en el encabezado`,
  extraer_tareas: (input) =>
    `[Mock - Tareas extraidas de "${input.slice(0, 40)}..."]\n\n1. Verificar plazos procesales pendientes\n2. Preparar contestacion de demanda\n3. Solicitar documentacion al cliente\n4. Coordinar con perito designado\n5. Presentar escrito antes del vencimiento`,
};

export async function consultarIA(
  proveedor: Proveedor,
  accion: Accion,
  entrada: string
): Promise<string> {
  await new Promise((r) => setTimeout(r, 800 + Math.random() * 700));
  const fn = mockResponses[accion];
  return `[Proveedor: ${proveedor}]\n\n${fn(entrada)}`;
}
