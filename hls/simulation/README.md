# Teste do filtro Sobel com imagem no Windows

Este teste executa o `sobel_filter.cpp` do projeto no computador, sem Vivado,
Vitis HLS ou placa. Os arquivos nesta pasta simulam os tipos e streams usados
pelo filtro; eles nao devem ser adicionados ao projeto HLS da FPGA.

## Requisitos

- Python com Pillow (`python -m pip install Pillow` se necessario).
- Compilador MSYS2 UCRT64 GCC em `C:\msys64\ucrt64\bin\g++.exe`.
- [Tipos de simulacao da Xilinx](https://github.com/Xilinx/HLS_arbitrary_Precision_Types)
  clonados em `Documents\hls-simulacao\HLS_arbitrary_Precision_Types`.

## Executar

1. Copie uma imagem para `Documents\hls-simulacao` e chame-a `entrada.png`.
2. No PowerShell, na raiz deste repositorio, execute:

   ```powershell
   python .\hls\simulation\run_sobel.py "$HOME\Documents\hls-simulacao\entrada.png" "$HOME\Documents\hls-simulacao\resultado.png"
   ```

3. Abra `resultado.png` na mesma pasta. A imagem de entrada nao e alterada.

O programa compila o filtro e o executa com um quadro. A largura nao pode ser
maior que `SOBEL_MAX_WIDTH`, definida em `sobel_filter.hpp` (1920 por padrao).
O resultado e binario: branco nas bordas que atingem o limiar e preto no restante.

O teste verifica o calculo C++ e os marcadores de inicio de quadro e fim de
linha produzidos nessa simulacao. Nao verifica a sintese, temporizacao, reset,
backpressure ou conexoes reais do sistema AXI na placa.

## C Simulation no Vivado HLS

Coloque `sobel_filter.cpp`, `sobel_filter.hpp` e `sobel_filter_tb.cpp` na mesma
pasta. Adicione `sobel_filter.cpp` como design, selecione `sobel_filter` como
top function e adicione `sobel_filter_tb.cpp` como testbench. Caso necessario,
adicione a pasta ao caminho de inclusao do design e do testbench. Em seguida,
execute **C Simulation**; o resultado esperado contem `PASS: Sobel C simulation`.

Esse testbench gera quatro quadros pequenos automaticamente e verifica os
pixels e sinais laterais; ele nao abre fotos nem cria imagens. Nao adicione
os arquivos da pasta `simulation` ao projeto Vivado HLS.

O filtro retorna quando a entrada pre-carregada acaba apenas na simulacao C;
o trecho e excluido da sintese por `__SYNTHESIS__`, e o hardware continua
processando pixels continuamente. A C Simulation nao verifica o RTL nem
substitui o teste de integracao na placa. Este testbench nao foi validado para
co-simulacao RTL.
