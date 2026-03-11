import { useEditor, EditorContent } from '@tiptap/react';
import StarterKit from '@tiptap/starter-kit';
import TextAlign from '@tiptap/extension-text-align';
import { useAppStore } from '@/store/useAppStore';

const templates = {
  simple: '<p><strong>Escrito simple</strong></p><p>Señor Juez:</p>',
  pronto: '<p><strong>Pronto despacho</strong></p><p>Solicito pronto despacho...</p>',
  documental: '<p><strong>Acompaño documental</strong></p><p>Adjunto documental...</p>'
};

export function EditorPage() {
  const { drafts, saveDraft, settings } = useAppStore();
  const editor = useEditor({
    extensions: [StarterKit, TextAlign.configure({ types: ['heading', 'paragraph'] })],
    content: drafts[0]?.content ?? templates.simple,
    editorProps: { attributes: { class: 'min-h-72 rounded-xl border border-slate-300 p-4 bg-white', style: `font-family:${settings.preferredEditorFont};font-size:12pt;line-height:1.5;text-align:justify;` } }
  });

  return <section className="space-y-3">
    <div className="card flex gap-2 text-sm">
      <button onClick={() => editor?.chain().focus().toggleBold().run()}>Negrita</button>
      <button onClick={() => editor?.chain().focus().toggleItalic().run()}>Cursiva</button>
      <button onClick={() => editor?.commands.setContent(templates.pronto)}>Plantilla pronto despacho</button>
      <button onClick={() => saveDraft({ id: 'd1', title: 'Borrador actual', content: editor?.getHTML() ?? '', updatedAt: new Date().toISOString() })}>Guardar local</button>
    </div>
    <EditorContent editor={editor} />
    <p className="text-sm">Palabras: {editor?.getText().split(/\s+/).filter(Boolean).length ?? 0}</p>
  </section>;
}
