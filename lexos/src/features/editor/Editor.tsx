import { useState, useCallback } from 'react';
import { useEditor, EditorContent } from '@tiptap/react';
import StarterKit from '@tiptap/starter-kit';
import TextAlign from '@tiptap/extension-text-align';
import Underline from '@tiptap/extension-underline';
import {
  FileEdit,
  Bold,
  Italic,
  UnderlineIcon,
  AlignLeft,
  AlignCenter,
  AlignRight,
  AlignJustify,
  Save,
  FileText,
} from 'lucide-react';
import { escritosRepo } from '../../repositories';
import { useAppStore } from '../../store/useAppStore';
import type { Escrito } from '../../types/models';

const plantillas: Record<string, string> = {
  'Escrito simple': `<p style="text-align: justify"><strong>PROMUEVE DEMANDA</strong></p>
<p style="text-align: justify">Sr. Juez:</p>
<p style="text-align: justify">[Nombre], por derecho propio, con domicilio real en [domicilio], constituyendo domicilio procesal en [domicilio procesal], a V.S. respetuosamente digo:</p>
<p style="text-align: justify"><strong>I. OBJETO</strong></p>
<p style="text-align: justify">Que vengo a promover demanda contra [demandado], con domicilio en [domicilio], por [objeto de la demanda], por las razones de hecho y de derecho que seguidamente expongo.</p>
<p style="text-align: justify"><strong>II. HECHOS</strong></p>
<p style="text-align: justify">[Relato de los hechos]</p>
<p style="text-align: justify"><strong>III. DERECHO</strong></p>
<p style="text-align: justify">[Fundamentos juridicos]</p>
<p style="text-align: justify"><strong>IV. PETITORIO</strong></p>
<p style="text-align: justify">Por todo lo expuesto, solicito a V.S.:</p>
<p style="text-align: justify">1. Se tenga por presentada la demanda.</p>
<p style="text-align: justify">2. Se corra traslado al demandado.</p>
<p style="text-align: justify">Proveer de conformidad. Sera justicia.</p>`,
  'Pronto despacho': `<p style="text-align: justify"><strong>SOLICITA PRONTO DESPACHO</strong></p>
<p style="text-align: justify">Sr. Juez:</p>
<p style="text-align: justify">[Nombre], en los autos caratulados "[Caratula]" (Expte. N [numero]), a V.S. respetuosamente digo:</p>
<p style="text-align: justify">Que habiendo transcurrido el plazo legal sin que se haya proveido la presentacion de fecha [fecha], vengo a solicitar a V.S. se sirva dictar el proveido correspondiente.</p>
<p style="text-align: justify">Proveer de conformidad. Sera justicia.</p>`,
  'Acompaño documental': `<p style="text-align: justify"><strong>ACOMPAÑA DOCUMENTAL</strong></p>
<p style="text-align: justify">Sr. Juez:</p>
<p style="text-align: justify">[Nombre], en los autos caratulados "[Caratula]" (Expte. N [numero]), a V.S. respetuosamente digo:</p>
<p style="text-align: justify">Que vengo a acompanar la siguiente documentacion:</p>
<p style="text-align: justify">1. [Descripcion del documento 1]</p>
<p style="text-align: justify">2. [Descripcion del documento 2]</p>
<p style="text-align: justify">Solicito se tenga presente la documentacion adjunta y se agregue a los autos.</p>
<p style="text-align: justify">Proveer de conformidad. Sera justicia.</p>`,
};

export default function EditorPage() {
  const { settings } = useAppStore();
  const [titulo, setTitulo] = useState('');
  const [borradores, setBorradores] = useState<Escrito[]>(() => escritosRepo.getAll());
  const [saved, setSaved] = useState(false);

  const editor = useEditor({
    extensions: [
      StarterKit,
      Underline,
      TextAlign.configure({ types: ['heading', 'paragraph'] }),
    ],
    content: '<p>Comienza a escribir tu escrito juridico aqui...</p>',
  });

  const wordCount = useCallback(() => {
    if (!editor) return 0;
    return editor.getText().split(/\s+/).filter(Boolean).length;
  }, [editor]);

  const loadPlantilla = (name: string) => {
    if (editor && plantillas[name]) {
      editor.commands.setContent(plantillas[name]);
      setTitulo(name);
    }
  };

  const loadBorrador = (b: Escrito) => {
    if (editor) {
      editor.commands.setContent(b.contenido);
      setTitulo(b.titulo);
    }
  };

  const guardar = () => {
    if (!editor || !titulo.trim()) return;
    const ahora = new Date().toISOString();
    const escrito: Escrito = {
      id: `esc_${Date.now()}`,
      titulo: titulo.trim(),
      contenido: editor.getHTML(),
      fechaCreacion: ahora,
      fechaModificacion: ahora,
    };
    escritosRepo.create(escrito);
    setBorradores(escritosRepo.getAll());
    setSaved(true);
    setTimeout(() => setSaved(false), 2000);
  };

  const fontFamily = settings.fuenteEditor;

  return (
    <div className="space-y-6">
      <h1 className="text-2xl font-bold flex items-center gap-2">
        <FileEdit className="w-6 h-6 text-violet-500" />
        Editor de Escritos
      </h1>

      <div className="grid grid-cols-1 lg:grid-cols-4 gap-6">
        {/* Editor principal */}
        <div className="lg:col-span-3 space-y-4">
          <input
            type="text"
            value={titulo}
            onChange={(e) => setTitulo(e.target.value)}
            placeholder="Titulo del escrito..."
            className="w-full p-2 text-sm rounded-lg border border-slate-200 dark:border-slate-600 bg-white dark:bg-slate-800 focus:outline-none focus:ring-2 focus:ring-violet-400"
          />

          {/* Toolbar */}
          {editor && (
            <div className="flex flex-wrap items-center gap-1 p-2 bg-white dark:bg-slate-800 rounded-lg border border-slate-200 dark:border-slate-700">
              <ToolbarBtn
                active={editor.isActive('bold')}
                onClick={() => editor.chain().focus().toggleBold().run()}
              >
                <Bold className="w-4 h-4" />
              </ToolbarBtn>
              <ToolbarBtn
                active={editor.isActive('italic')}
                onClick={() => editor.chain().focus().toggleItalic().run()}
              >
                <Italic className="w-4 h-4" />
              </ToolbarBtn>
              <ToolbarBtn
                active={editor.isActive('underline')}
                onClick={() => editor.chain().focus().toggleUnderline().run()}
              >
                <UnderlineIcon className="w-4 h-4" />
              </ToolbarBtn>
              <div className="w-px h-6 bg-slate-200 dark:bg-slate-600 mx-1" />
              <ToolbarBtn
                active={editor.isActive({ textAlign: 'left' })}
                onClick={() => editor.chain().focus().setTextAlign('left').run()}
              >
                <AlignLeft className="w-4 h-4" />
              </ToolbarBtn>
              <ToolbarBtn
                active={editor.isActive({ textAlign: 'center' })}
                onClick={() => editor.chain().focus().setTextAlign('center').run()}
              >
                <AlignCenter className="w-4 h-4" />
              </ToolbarBtn>
              <ToolbarBtn
                active={editor.isActive({ textAlign: 'right' })}
                onClick={() => editor.chain().focus().setTextAlign('right').run()}
              >
                <AlignRight className="w-4 h-4" />
              </ToolbarBtn>
              <ToolbarBtn
                active={editor.isActive({ textAlign: 'justify' })}
                onClick={() => editor.chain().focus().setTextAlign('justify').run()}
              >
                <AlignJustify className="w-4 h-4" />
              </ToolbarBtn>
              <div className="w-px h-6 bg-slate-200 dark:bg-slate-600 mx-1" />
              <select
                onChange={(e) => loadPlantilla(e.target.value)}
                defaultValue=""
                className="text-xs p-1.5 rounded border border-slate-200 dark:border-slate-600 bg-slate-50 dark:bg-slate-700"
              >
                <option value="" disabled>
                  Plantillas...
                </option>
                {Object.keys(plantillas).map((name) => (
                  <option key={name} value={name}>
                    {name}
                  </option>
                ))}
              </select>
              <div className="ml-auto flex items-center gap-3">
                <span className="text-xs text-slate-500">{wordCount()} palabras</span>
                <button
                  onClick={guardar}
                  className="flex items-center gap-1 px-3 py-1.5 bg-violet-600 text-white rounded-lg text-xs hover:bg-violet-700"
                >
                  <Save className="w-3 h-3" />
                  Guardar
                </button>
                {saved && (
                  <span className="text-xs text-green-600">Guardado</span>
                )}
              </div>
            </div>
          )}

          {/* Editor content */}
          <div
            className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 min-h-[400px]"
            style={{ fontFamily }}
          >
            <EditorContent editor={editor} />
          </div>
        </div>

        {/* Sidebar - borradores */}
        <div className="space-y-3">
          <h3 className="font-semibold text-sm flex items-center gap-2">
            <FileText className="w-4 h-4" />
            Borradores guardados
          </h3>
          {borradores.length === 0 ? (
            <p className="text-xs text-slate-500">Sin borradores.</p>
          ) : (
            borradores.map((b) => (
              <button
                key={b.id}
                onClick={() => loadBorrador(b)}
                className="w-full text-left p-3 bg-white dark:bg-slate-800 rounded-lg border border-slate-200 dark:border-slate-700 hover:border-violet-400 text-sm transition-colors"
              >
                <div className="font-medium truncate">{b.titulo}</div>
                <div className="text-xs text-slate-500 mt-1">
                  {new Date(b.fechaModificacion).toLocaleDateString('es-AR')}
                </div>
              </button>
            ))
          )}
        </div>
      </div>
    </div>
  );
}

function ToolbarBtn({
  active,
  onClick,
  children,
}: {
  active: boolean;
  onClick: () => void;
  children: React.ReactNode;
}) {
  return (
    <button
      onClick={onClick}
      className={`p-1.5 rounded transition-colors ${
        active
          ? 'bg-violet-100 text-violet-700 dark:bg-violet-900 dark:text-violet-300'
          : 'hover:bg-slate-100 dark:hover:bg-slate-700'
      }`}
    >
      {children}
    </button>
  );
}
