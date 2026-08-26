# gth - Robust Task System (C89, pthreads)

Targets:
- Linux 32-bit / 64-bit
- macOS 32-bit / 64-bit (toolchain must support 32-bit if you really need it)

Features:
- Thread pool with sleeping workers (no busy-wait)
- Work stealing (locked deques)
- Global fallback queue
- Task handles (futures): wait / query / cancel (best effort)
- Wait groups (barriers)
- Dependencies:
  - build graphs using gth_task_create + gth_task_add_prereq + gth_task_kick
  - simple continuations with gth_then
- Parallel-for helper
- Custom allocator hooks

## Build (Linux/macOS)

```bash
cc -std=c89 -O2 -pthread gth.c your_app.c -o app
```

### 32-bit
If your toolchain supports it:
```bash
cc -m32 -std=c89 -O2 -pthread gth.c your_app.c -o app32
```

## Usage notes (robust + general)

- Treat tasks as **pure work**: avoid touching UI/GPU contexts from worker threads.
- Use **gth_group** as your "frame barrier" or "operation barrier".
- Use **gth_pump** in the main loop if you want the main thread to help (useful for tools).
- Always call **gth_task_release** when you're done with a task handle returned by gth_submit / gth_then / gth_task_create.
