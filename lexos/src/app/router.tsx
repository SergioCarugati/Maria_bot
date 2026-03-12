import { createBrowserRouter } from 'react-router-dom';
import Shell from './shell';
import Splash from '../features/splash/Splash';
import Dashboard from '../features/dashboard/Dashboard';
import Portales from '../features/portales/Portales';
import Expedientes from '../features/expedientes/Expedientes';
import Editor from '../features/editor/Editor';
import Calendario from '../features/calendario/Calendario';
import Calculadora from '../features/calculadora/Calculadora';
import Asistente from '../features/asistente/Asistente';
import Firma from '../features/firma/Firma';
import Conectividad from '../features/conectividad/Conectividad';
import Ajustes from '../features/ajustes/Ajustes';

export const router = createBrowserRouter([
  {
    path: '/splash',
    element: <Splash />,
  },
  {
    element: <Shell />,
    children: [
      { path: '/', element: <Dashboard /> },
      { path: '/portales', element: <Portales /> },
      { path: '/expedientes', element: <Expedientes /> },
      { path: '/editor', element: <Editor /> },
      { path: '/calendario', element: <Calendario /> },
      { path: '/calculadora', element: <Calculadora /> },
      { path: '/asistente', element: <Asistente /> },
      { path: '/firma', element: <Firma /> },
      { path: '/conectividad', element: <Conectividad /> },
      { path: '/ajustes', element: <Ajustes /> },
    ],
  },
]);
