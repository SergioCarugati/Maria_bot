import { useForm } from 'react-hook-form';
import { useAppStore } from '@/store/useAppStore';
import type { AppSettings } from '@/types/models';

export function AjustesPage() {
  const settings = useAppStore((s) => s.settings);
  const saveSettings = useAppStore((s) => s.saveSettings);
  const { register, handleSubmit } = useForm<AppSettings>({ defaultValues: settings });

  return <form className="card grid gap-3 md:grid-cols-2" onSubmit={handleSubmit((v) => saveSettings(v))}>
    <select className="input" {...register('theme')}><option value="light">Claro</option><option value="dark">Oscuro</option></select>
    <select className="input" {...register('uiScale')}><option value="compacta">Compacta</option><option value="normal">Normal</option><option value="amplia">Amplia</option></select>
    <input className="input" {...register('studioName')} placeholder="Nombre del estudio"/>
    <input className="input" {...register('professionalName')} placeholder="Profesional"/>
    <select className="input" {...register('preferredEditorFont')}><option>Arial</option><option>Times New Roman</option><option>Calibri</option><option>Garamond</option></select>
    <button className="rounded-xl bg-slate-900 px-3 py-2 text-white">Guardar ajustes</button>
  </form>;
}
