# Selecao dos filtros em C (ARM bare-metal)

O programa roda no processador ARM do Zynq, nao no HLS. Todos os filtros
continuam processando em hardware; o software le os switches e envia o numero
da imagem que deve ser exibida.

## Regras

Os switches sao ativos em nivel alto: bit 1 significa switch ligado.

| Entrada | Selecao enviada |
| --- | --- |
| Nenhum switch ligado | 0: imagem original |
| SW0 ligado | 1: filtro 1 |
| SW1 ligado, SW0 desligado | 2: filtro 2 |
| SW2 ligado, SW0 e SW1 desligados | 3: filtro 3 |
| SW3 ligado, SW0 a SW2 desligados | 4: filtro 4 |

Quando varios switches estao ligados, vence o de menor numero. Os bits acima
de SW3 sao ignorados. A associacao dos numeros aos algoritmos sera definida
ao conectar os filtros.

## Ligacao proposta no Vivado

```text
Switches SW[3:0] --> sincronizadores --> AXI GPIO canal 1 (entrada, 4 bits)
                                               |
                                      AXI <--> ARM / main.c
                                               |
                                      AXI GPIO canal 2 (saida, 3 bits)
                                               |
                                               v
Camera --> entrada de video --> duplicador --> filtros --> roteador --> video
                                  |                          ^
                                  +--> imagem original ------+
```

O programa nao recebe os pixels: escreve somente um codigo de selecao. Ainda
e necessario um roteador de video em hardware para encaminhar o fluxo
selecionado. Os filtros nao selecionados devem continuar tendo suas saidas
consumidas/descartadas. O roteador deve respeitar o protocolo AXI4-Stream,
inclusive durante mudancas da selecao. Este software nao implementa esse
roteador nem garante troca no inicio do quadro.

1. Adicione um **AXI GPIO** com dois canais, por exemplo `axi_gpio_0`.
2. Configure o canal 1 como entrada de 4 bits e conecte SW0 ao bit 0,
   SW1 ao bit 1, SW2 ao bit 2 e SW3 ao bit 3. Use sincronizadores para os
   sinais externos antes da leitura pelo GPIO. Inverta a polaridade se a
   placa usar switches ativos em nivel baixo.
3. Configure o canal 2 como saida de 3 bits, com valor inicial de dados zero.
   Conecte-o a entrada de selecao do roteador (codigos 0 a 4).
4. Conecte `S_AXI` ao `M_AXI_GP0` do PS por interconexao AXI apropriada,
   configure clock/reset e atribua um endereco no Address Editor.
5. Mantenha GPIO e controle do roteador no mesmo dominio de clock, ou
   implemente uma transferencia coerente do codigo entre os dominios.
6. Defina os pinos dos switches no arquivo de constraints da placa.
7. Gere o bitstream e exporte o hardware com o bitstream para SDK/Vitis.

O Block Design deste repositorio ainda nao inclui essa ligacao. Camera,
filtros, roteador e saida de video precisam de integracao separada.

## Aplicacao standalone no SDK/Vitis

1. Crie uma plataforma/BSP standalone para o ARM a partir do hardware
   exportado e uma aplicacao C vazia.
2. Adicione [main.c](./main.c), [filter_select.c](./filter_select.c) e
   [filter_select.h](./filter_select.h) a aplicacao. Nao os adicione ao HLS.
3. Confira `FILTER_GPIO_ID` em `main.c` com o `xparameters.h` gerado.
   O exemplo usa `XPAR_AXI_GPIO_0_DEVICE_ID` em BSP classico e
   `XPAR_XGPIO_0_BASEADDR` em BSP com SDT. Ajuste o identificador se houver
   outros GPIOs ou se a ferramenta gerar outro nome.
4. Configure a UART de saida do BSP para observar as mensagens.
5. Compile, programe a FPGA e execute a aplicacao no ARM.

O programa inicializa a selecao em 0, consulta os switches a cada 10 ms e
escreve no GPIO somente quando a selecao muda. O periodo e de consulta,
nao um debounce nem uma garantia de latencia visual. A configuracao da camera
e da saida de video nao faz parte desta aplicacao.

## Teste da regra de selecao no computador

Na raiz do repositorio, usando GCC no PowerShell:

```powershell
$testExe = Join-Path $env:TEMP ('psn50-filter-select-' + [guid]::NewGuid().ToString('N') + '.exe')
try {
    gcc -std=c99 -Wall -Wextra -Werror -pedantic -I .\sw .\sw\filter_select.c .\sw\tests\filter_select_test.c -o $testExe
    if ($LASTEXITCODE -ne 0) { throw 'Falha ao compilar o teste.' }
    & $testExe
    if ($LASTEXITCODE -ne 0) { throw 'Falha no teste de selecao.' }
} finally {
    if (Test-Path -LiteralPath $testExe) { Remove-Item -LiteralPath $testExe }
}
```

Se o GCC nao estiver no PATH, adicione seu diretorio ao PATH da sessao.
Para o MSYS2 UCRT64 instalado em `C:\msys64`, por exemplo:
`$env:PATH = 'C:\msys64\ucrt64\bin;' + $env:PATH`.
O teste verifica as 16 combinacoes e a prioridade, mas nao valida os drivers
Xilinx, a aplicacao ARM, os pinos, o roteador AXI ou a imagem na placa. Esses
itens exigem o BSP gerado e teste de integracao com o hardware.
