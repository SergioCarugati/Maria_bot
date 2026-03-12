import { useState } from 'react';
import { Calculator, Delete } from 'lucide-react';

export default function Calculadora() {
  const [display, setDisplay] = useState('0');
  const [expression, setExpression] = useState('');

  const append = (val: string) => {
    if (display === '0' && !['.','+','-','*','/'].includes(val)) {
      setDisplay(val);
      setExpression(val);
    } else {
      setDisplay(display + val);
      setExpression(expression + val);
    }
  };

  const clear = () => {
    setDisplay('0');
    setExpression('');
  };

  const backspace = () => {
    if (display.length <= 1) {
      clear();
    } else {
      setDisplay(display.slice(0, -1));
      setExpression(expression.slice(0, -1));
    }
  };

  const calculate = () => {
    try {
      const sanitized = expression.replace(/[^0-9+\-*/().]/g, '');
      if (!sanitized) return;
      const result = new Function(`return (${sanitized})`)();
      const formatted = typeof result === 'number' ? String(Math.round(result * 1e10) / 1e10) : 'Error';
      setDisplay(formatted);
      setExpression(formatted);
    } catch {
      setDisplay('Error');
      setExpression('');
    }
  };

  const buttons = [
    ['C', 'DEL', '(', ')'],
    ['7', '8', '9', '/'],
    ['4', '5', '6', '*'],
    ['1', '2', '3', '-'],
    ['0', '.', '=', '+'],
  ];

  const handleClick = (btn: string) => {
    if (btn === 'C') clear();
    else if (btn === 'DEL') backspace();
    else if (btn === '=') calculate();
    else append(btn);
  };

  const isOperator = (b: string) => ['+', '-', '*', '/', '(', ')'].includes(b);

  return (
    <div className="space-y-6">
      <h1 className="text-2xl font-bold flex items-center gap-2">
        <Calculator className="w-6 h-6 text-rose-500" />
        Calculadora
      </h1>

      <div className="max-w-sm mx-auto">
        <div className="bg-white dark:bg-slate-800 rounded-xl shadow-sm border border-slate-200 dark:border-slate-700 overflow-hidden">
          {/* Display */}
          <div className="p-4 bg-slate-50 dark:bg-slate-900 border-b border-slate-200 dark:border-slate-700">
            <div className="text-right text-xs text-slate-400 h-5 overflow-hidden">
              {expression || ' '}
            </div>
            <div className="text-right text-3xl font-mono font-bold truncate">
              {display}
            </div>
          </div>

          {/* Buttons */}
          <div className="p-3 grid grid-cols-4 gap-2">
            {buttons.flat().map((btn, i) => (
              <button
                key={i}
                onClick={() => handleClick(btn)}
                className={`p-3 rounded-lg text-sm font-semibold transition-colors ${
                  btn === 'C'
                    ? 'bg-red-100 text-red-600 hover:bg-red-200 dark:bg-red-900/30 dark:text-red-400'
                    : btn === 'DEL'
                      ? 'bg-amber-100 text-amber-600 hover:bg-amber-200 dark:bg-amber-900/30 dark:text-amber-400'
                      : btn === '='
                        ? 'bg-rose-500 text-white hover:bg-rose-600'
                        : isOperator(btn)
                          ? 'bg-slate-200 dark:bg-slate-700 hover:bg-slate-300 dark:hover:bg-slate-600'
                          : 'bg-white dark:bg-slate-800 border border-slate-200 dark:border-slate-600 hover:bg-slate-50 dark:hover:bg-slate-700'
                }`}
              >
                {btn === 'DEL' ? <Delete className="w-4 h-4 mx-auto" /> : btn}
              </button>
            ))}
          </div>
        </div>
      </div>
    </div>
  );
}
