import { Settings } from 'lucide-react';
import { useAppStore } from '../../store/useAppStore';
import type { UIScale, EditorFont } from '../../types/models';

export default function Ajustes() {
  const { settings, updateSettings } = useAppStore();

  return (
    <div className="space-y-6">
      <h1 className="text-2xl font-bold flex items-center gap-2">
        <Settings className="w-6 h-6 text-slate-500" />
        Ajustes
      </h1>

      <div className="max-w-2xl space-y-6">
        {/* Tema */}
        <Card title="Apariencia">
          <div className="space-y-4">
            <div>
              <label className="block text-sm font-medium mb-2">Tema</label>
              <div className="flex gap-3">
                <ThemeBtn
                  active={settings.tema === 'claro'}
                  onClick={() => updateSettings({ tema: 'claro' })}
                  label="Claro"
                />
                <ThemeBtn
                  active={settings.tema === 'oscuro'}
                  onClick={() => updateSettings({ tema: 'oscuro' })}
                  label="Oscuro"
                />
              </div>
            </div>

            <div>
              <label className="block text-sm font-medium mb-2">Escala de UI</label>
              <div className="flex gap-3">
                {(['compacta', 'normal', 'amplia'] as UIScale[]).map((s) => (
                  <ThemeBtn
                    key={s}
                    active={settings.escala === s}
                    onClick={() => updateSettings({ escala: s })}
                    label={s.charAt(0).toUpperCase() + s.slice(1)}
                  />
                ))}
              </div>
            </div>
          </div>
        </Card>

        {/* Profesional */}
        <Card title="Datos del estudio">
          <div className="space-y-4">
            <div>
              <label className="block text-xs font-medium text-slate-600 dark:text-slate-400 mb-1">
                Nombre del estudio
              </label>
              <input
                type="text"
                value={settings.nombreEstudio}
                onChange={(e) => updateSettings({ nombreEstudio: e.target.value })}
                className="input-field"
              />
            </div>
            <div>
              <label className="block text-xs font-medium text-slate-600 dark:text-slate-400 mb-1">
                Nombre del profesional
              </label>
              <input
                type="text"
                value={settings.nombreProfesional}
                onChange={(e) => updateSettings({ nombreProfesional: e.target.value })}
                className="input-field"
              />
            </div>
          </div>
        </Card>

        {/* Editor */}
        <Card title="Editor de escritos">
          <div>
            <label className="block text-xs font-medium text-slate-600 dark:text-slate-400 mb-1">
              Fuente preferida
            </label>
            <select
              value={settings.fuenteEditor}
              onChange={(e) =>
                updateSettings({ fuenteEditor: e.target.value as EditorFont })
              }
              className="input-field"
            >
              {(['Arial', 'Times New Roman', 'Calibri', 'Garamond'] as EditorFont[]).map(
                (f) => (
                  <option key={f} value={f}>
                    {f}
                  </option>
                )
              )}
            </select>
          </div>
        </Card>
      </div>
    </div>
  );
}

function Card({ title, children }: { title: string; children: React.ReactNode }) {
  return (
    <div className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 p-5">
      <h2 className="font-semibold mb-4">{title}</h2>
      {children}
    </div>
  );
}

function ThemeBtn({
  active,
  onClick,
  label,
}: {
  active: boolean;
  onClick: () => void;
  label: string;
}) {
  return (
    <button
      onClick={onClick}
      className={`px-4 py-2 rounded-lg text-sm font-medium transition-colors ${
        active
          ? 'bg-blue-600 text-white'
          : 'bg-slate-100 dark:bg-slate-700 hover:bg-slate-200 dark:hover:bg-slate-600'
      }`}
    >
      {label}
    </button>
  );
}
