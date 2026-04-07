# Otimizador de Processos

Projeto em C++ para visualizar processos ativos do Windows, consumo de memória e sugestões simples de acompanhamento.

## Compilar

### Visual Studio Developer Command Prompt
```bat
cl /EHsc main.cpp /link psapi.lib
```

### MinGW
```bat
g++ -std=c++17 main.cpp -lpsapi -o process_optimizer.exe
```
