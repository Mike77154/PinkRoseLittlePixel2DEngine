# VNglutoNeu — leyes del canon

1. **El opcode es semántico, no cosmético.**  
   `bgload`, `background`, `scene`, `backdrop` pueden convivir afuera, pero el backend ejecuta solo un canon fijo.

2. **El runtime jamás ve aliases.**  
   El alias muere en parser/transpiler.

3. **El frontend puede mutar por proyecto.**  
   Todo spelling raro se resuelve con `bind statement`.

4. **Los natives nunca contaminan el core.**  
   Todo lo host-specific entra por `NATIVE`, `HOSTCALL`, `PLUGIN`, `EMIT`.

5. **Sin malloc no significa sin estructura.**  
   Significa: límites claros, arena lineal, symtab, arrays fijos, errores deterministas.

6. **El IR manda.**  
   Si dos dialectos no colapsan limpiamente a un mismo IR, todavía no están bien modelados.

7. **Statement family > syntax sugar.**  
   El DSL puede verse como Ren'Py, KAG o VNDS; el backend no.
