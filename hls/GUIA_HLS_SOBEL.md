# Criando e adicionando o IP Sobel ao Vivado

Este guia documenta como transformar o filtro Sobel em C++ em um IP de hardware usando HLS e como disponibilizar esse IP no projeto Vivado existente. Ele cobre a criação dos arquivos do filtro, a síntese HLS, a exportação do IP e sua inclusão no Block Design.

> **Limite deste procedimento:** ao final, o IP Sobel aparece como bloco no Vivado, mas ainda não está conectado a uma câmera, a uma saída de vídeo ou a um caminho de dados AXI. A Pcam não será lida e a FPGA não executará o filtro só por adicionar o bloco.

A escolha do filtro pelos switches será feita por uma aplicação C bare-metal
no ARM, separada do código HLS. Veja a [seleção em software](../sw/README.md)
para as regras e a ligação proposta via AXI GPIO. O hardware ainda precisa
encaminhar o fluxo de vídeo escolhido pelo software.

## Requisitos

- Vivado 2019.2 e Vitis HLS 2019.2 instalados.
- Um projeto Vivado existente para o dispositivo alvo.
- Os arquivos `sobel_filter.cpp` e `sobel_filter.hpp`.

Os arquivos de exemplo deste repositório são [sobel_filter.cpp](./sobel_filter.cpp) e [sobel_filter.hpp](./sobel_filter.hpp). O exemplo foi sintetizado para a peça `xc7z010clg400-1`, usada pela Zybo Z7-10. Se o dispositivo for diferente, selecione a peça correspondente à sua placa.

## 1. Criar os arquivos C++ e HPP

Crie uma pasta para o projeto HLS e coloque nela os dois arquivos:

- **`sobel_filter.cpp`**: contém a implementação do algoritmo e a função de nível superior (`top`).
- **`sobel_filter.hpp`**: contém os tipos, as configurações e a declaração da função compartilhados com a implementação.

O `.cpp` inclui o cabeçalho com:

```cpp
#include "sobel_filter.hpp"
```

O `.hpp` deste exemplo define um pixel AXI4-Stream de 24 bits e declara a função:

```cpp
typedef ap_axiu<24, 1, 1, 1> axis_pixel_t;

void sobel_filter(hls::stream<axis_pixel_t>& in_stream,
                  hls::stream<axis_pixel_t>& out_stream);
```

O código interpreta `data[23:16]` como vermelho, `data[15:8]` como verde e `data[7:0]` como azul. `user` indica o início do quadro e `last` indica o fim da linha. A largura máxima padrão é 1920 pixels, e o limiar Sobel padrão é 512; ambos podem ser alterados no cabeçalho.

Mantenha os dois arquivos na mesma pasta. Se os arquivos estiverem separados, configure no HLS o caminho de inclusão do diretório que contém `sobel_filter.hpp`.

## 2. Criar um projeto HLS

1. Abra o **Vitis HLS 2019.2**.
2. Crie um projeto novo e escolha uma pasta de trabalho e um nome, por exemplo, `sobel_filter`.
3. Na etapa **Add/Remove Files**, adicione `sobel_filter.cpp` como arquivo de design.
4. Se a interface permitir adicionar arquivos de cabeçalho, adicione também `sobel_filter.hpp`. Caso contrário, o `#include` deve encontrá-lo porque está na mesma pasta do `.cpp`; se não encontrar, configure o caminho de inclusão.
5. Defina **Top Function** como `sobel_filter`. Esse nome deve corresponder exatamente à função pública definida no `.cpp`.
6. Na etapa **Test Bench**, deixe vazio para repetir o fluxo básico descrito aqui. Um testbench é opcional, mas sem ele a síntese não valida funcionalmente o algoritmo com quadros de teste.
7. Crie uma solução (por exemplo, `solution1`), selecione a peça `xc7z010clg400-1` e informe um período de clock de `10 ns` (100 MHz), se solicitado.
8. Deixe **Vitis bottom-up flow** desmarcado. Mantenha a incerteza de clock no valor padrão, salvo se houver um requisito específico do projeto.

## 3. Executar a síntese HLS

1. Confirme que `sobel_filter` está selecionada como função de topo.
2. Execute **C Synthesis**.
3. Aguarde a conclusão e confira o log. Se houver erro, corrija-o antes de exportar.

Uma síntese concluída significa que o HLS conseguiu gerar uma implementação RTL a partir do código. **Não** significa que o algoritmo foi verificado com uma imagem, que a câmera funciona ou que o projeto completo cabe na FPGA.

## 4. Exportar como IP

1. No menu do Vitis HLS, selecione **Solution → Export RTL**.
2. Escolha **IP Catalog** como formato de exportação.
3. Se a janela pedir uma linguagem RTL, escolha **Verilog**. O Vivado aceita o IP exportado nessa linguagem.
4. Mantenha as demais opções padrão e conclua a exportação.
5. No diretório da solução, confirme que o pacote foi criado em uma pasta como `solution1/impl/ip`. O pacote deve conter `component.xml` e arquivos RTL.

O IP exportado inclui interfaces AXI4-Stream de entrada e saída, além de clock e reset. Os nomes de instância e alguns nomes de sinais podem variar conforme o nome do projeto e da solução.

## 5. Registrar o repositório de IP no Vivado

1. Abra o projeto Vivado existente na versão compatível com o IP.
2. Abra **Tools → Settings → IP → Repository**.
3. Clique em **Add Repository** e selecione a pasta de pacote de IP, normalmente `<projeto HLS>/solution1/impl/ip`. Se o assistente apresentar a pasta do repositório em um nível acima, selecione a pasta indicada pelo assistente que contém o IP exportado.
4. Clique em **Apply** e depois em **OK** (ou apenas **OK**, se essa for a única opção).
5. No **IP Catalog**, procure `sobel_filter`. O IP deve aparecer como um IP HLS, com versão semelhante a `xilinx_com_hls_sobel_filter_1_0`.

Se não aparecer, reabra **IP Repository**, confirme o caminho e atualize/rescanne o catálogo de IP.

## 6. Adicionar o IP ao Block Design existente

1. Abra o Block Design existente.
2. Clique em **Add IP** (ou pressione `Ctrl+I`), pesquise `sobel_filter` e adicione o IP.
3. Salve o Block Design.
4. Se quiser apenas confirmar que o IP foi reconhecido, selecione o bloco e confira suas interfaces. Em geral, haverá:
   - `in_stream`: AXI4-Stream de entrada;
   - `out_stream`: AXI4-Stream de saída;
   - `ap_clk`: clock;
   - `ap_rst_n`: reset ativo em nível baixo.

**Não conecte `in_stream` diretamente ao Zynq PS nem execute Connection Automation esperando que a câmera seja ligada.** O filtro precisa de uma fonte de pixels AXI4-Stream compatível e de um consumidor na saída. Os dados, o início de quadro (`TUSER`), o fim de linha (`TLAST`), o clock, o reset e a largura/formatação do pixel precisam corresponder ao sistema de vídeo integrado.

---

# Creating the Sobel IP and adding it to Vivado

This guide documents how to turn the Sobel filter written in C++ into a hardware IP using HLS and make that IP available in an existing Vivado project. It covers creating the filter files, HLS synthesis, IP export, and adding the IP to a Block Design.

> **Scope limitation:** at the end of this procedure, the Sobel IP appears as a block in Vivado, but it is not connected to a camera, video output, or AXI data path. The Pcam will not be read, and the FPGA will not run the filter just because the block was added.

Switch-based filter selection runs in a separate bare-metal C application on
the ARM, not in HLS. See [software selection](../sw/README.md) for the rules
and proposed AXI GPIO connection. Hardware must still route the video stream
selected by the software.

## Requirements

- Vivado 2019.2 and Vitis HLS 2019.2 installed.
- An existing Vivado project for the target device.
- The `sobel_filter.cpp` and `sobel_filter.hpp` files.

The example files in this repository are [sobel_filter.cpp](./sobel_filter.cpp) and [sobel_filter.hpp](./sobel_filter.hpp). The example was synthesized for part `xc7z010clg400-1`, used by the Zybo Z7-10. If your device is different, select the part that matches your board.

## 1. Create the C++ and HPP files

Create a folder for the HLS project and put both files in it:

- **`sobel_filter.cpp`**: contains the algorithm implementation and the top-level function (`top`).
- **`sobel_filter.hpp`**: contains the types, settings, and function declaration shared with the implementation.

The `.cpp` includes the header with:

```cpp
#include "sobel_filter.hpp"
```

This example's `.hpp` defines a 24-bit AXI4-Stream pixel and declares the function:

```cpp
typedef ap_axiu<24, 1, 1, 1> axis_pixel_t;

void sobel_filter(hls::stream<axis_pixel_t>& in_stream,
                  hls::stream<axis_pixel_t>& out_stream);
```

The code interprets `data[23:16]` as red, `data[15:8]` as green, and `data[7:0]` as blue. `user` marks the start of a frame, and `last` marks the end of a line. The default maximum width is 1920 pixels, and the default Sobel threshold is 512; both can be changed in the header.

Keep both files in the same folder. If they are in different folders, configure the HLS include path to point to the directory containing `sobel_filter.hpp`.

## 2. Create an HLS project

1. Open **Vitis HLS 2019.2**.
2. Create a new project and choose a working directory and name, for example, `sobel_filter`.
3. In **Add/Remove Files**, add `sobel_filter.cpp` as a design file.
4. If the interface allows you to add header files, add `sobel_filter.hpp` as well. Otherwise, the `#include` should find it because it is in the same folder as the `.cpp`; if it does not, configure the include path.
5. Set **Top Function** to `sobel_filter`. This name must exactly match the public function defined in the `.cpp`.
6. In the **Test Bench** step, leave it empty to follow the basic flow described here. A testbench is optional, but without one synthesis does not functionally verify the algorithm with test frames.
7. Create a solution (for example, `solution1`), select part `xc7z010clg400-1`, and set the clock period to `10 ns` (100 MHz), if requested.
8. Leave **Vitis bottom-up flow** unchecked. Keep clock uncertainty at its default unless the project has a specific requirement.

## 3. Run HLS synthesis

1. Confirm that `sobel_filter` is selected as the top function.
2. Run **C Synthesis**.
3. Wait for it to complete and check the log. If there is an error, resolve it before exporting.

Successful synthesis means that HLS was able to generate an RTL implementation from the code. It does **not** mean that the algorithm was verified with an image, that the camera works, or that the complete project fits in the FPGA.

## 4. Export as an IP

1. In the Vitis HLS menu, select **Solution → Export RTL**.
2. Choose **IP Catalog** as the export format.
3. If the dialog asks for an RTL language, choose **Verilog**. Vivado can use the IP exported in this language.
4. Keep the remaining options at their defaults and complete the export.
5. In the solution directory, confirm that the package was created in a folder such as `solution1/impl/ip`. The package should contain `component.xml` and RTL files.

The exported IP includes AXI4-Stream input and output interfaces, along with clock and reset. Instance names and some signal names may vary with the project and solution names.

## 5. Register the IP repository in Vivado

1. Open the existing Vivado project in a version compatible with the IP.
2. Open **Tools → Settings → IP → Repository**.
3. Click **Add Repository** and select the IP package directory, normally `<HLS project>/solution1/impl/ip`. If the wizard presents the repository one level above, select the folder it indicates that contains the exported IP.
4. Click **Apply**, then **OK** (or just **OK** if it is the only option).
5. In **IP Catalog**, search for `sobel_filter`. It should appear as an HLS IP, with a version similar to `xilinx_com_hls_sobel_filter_1_0`.

If it does not appear, reopen **IP Repository**, confirm the path, and refresh/rescan the IP catalog.

## 6. Add the IP to the existing Block Design

1. Open the existing Block Design.
2. Click **Add IP** (or press `Ctrl+I`), search for `sobel_filter`, and add the IP.
3. Save the Block Design.
4. To confirm that Vivado recognized the IP, select the block and inspect its interfaces. It will generally have:
   - `in_stream`: AXI4-Stream input;
   - `out_stream`: AXI4-Stream output;
   - `ap_clk`: clock;
   - `ap_rst_n`: active-low reset.

**Do not connect `in_stream` directly to the Zynq PS or run Connection Automation expecting it to connect the camera.** The filter needs a compatible AXI4-Stream pixel source and an output consumer. Data, start-of-frame (`TUSER`), end-of-line (`TLAST`), clock, reset, and pixel width/format must match the integrated video system.

