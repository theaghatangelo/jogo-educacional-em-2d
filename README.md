# 🧬 PixelGENETICS

Jogo educacional em 2D sobre **genética**, feito em **linguagem C** com a biblioteca **Allegro 5**.
O jogador explora um mapa em pixel art e aprende, na prática, os conceitos de **dominante e recessivo**,
os experimentos de **Mendel** com ervilhas e casos de **herança genética humana**.

Projeto Integrador (PI II, 2026) da disciplina *Desenvolvimento de um Jogo Educacional em 2D*.

---

## 👥 Equipe PixelGENETICS

- Aghatangelo
- Lilian de Jesus Correia
- Ariane Lilian

---

## 🎮 Como jogar

### Instalação
1. Baixe o arquivo **`InstaladorPixelGENETICS.msi`**.
2. Dê dois cliques e siga o assistente de instalação.
3. Abra o jogo pelo atalho **PixelGENETICS** na Área de Trabalho ou no Menu Iniciar.

> Se o Windows mostrar o aviso *"O Windows protegeu o computador"*, clique em
> **Mais informações → Executar assim mesmo** (o instalador não tem assinatura digital paga).

**Requisitos:** Windows 10 ou 11 de 64 bits.

### Controles

| Tecla / ação | O que faz |
|---|---|
| **← →** e **ENTER** | Escolher o personagem na tela inicial |
| **W A S D** ou **setas** | Andar pelo mapa |
| **E** | Entrar nos locais e interagir |
| **E** ou **ESC** | Fechar o pop-up |
| **Mouse** | Clicar e arrastar nos mini jogos |
| **ESPAÇO** | Fisgar o peixe na pescaria |

---

## 🗺️ O que tem no jogo

### Fase 1 — A fazenda do Mendel
| Local | O que se aprende |
|---|---|
| **Fazenda de ervilhas** | Coletar ervilhas e descobrir quais características são **dominantes** e quais são **recessivas** |
| **Casa** | Montar as tabelas de cruzamento das ervilhas e das vagens |
| **Laboratório** | Cruzar ervilhas de linhagens puras e ver os resultados |
| **Lago** | Pescaria genética: pescar peixes **AA**, **Aa** e **aa** e entender por que dois peixes iguais por fora podem ter genes diferentes |

### Fase 2 — A vizinhança
Cada casa traz um caso de herança genética humana:

| Casa | Tema |
|---|---|
| 🟨 Amarela | Daltonismo |
| 🩷 Rosa | Tipo sanguíneo ABO |
| 🟩 Verde | Fator Rh |
| 🟦 Azul | Albinismo |
| 🟥 Vermelha | Sexo do bebê |

Ao concluir todas as casas, o jogador recebe um **certificado de conclusão**. 🎓

> 🥚 Dizem que tem um segredo escondido na fazenda... e que a vaca gosta muito dele.

---

## 🛠️ Como compilar (para desenvolvedores)

**Ferramentas:** Visual Studio 2022 (toolset v143), Allegro 5.2.11 via NuGet.

1. Clone o repositório e abra **`jogo-educacional-em-2d.sln`** no Visual Studio 2022.
   (Quem usa o Visual Studio 2026 pode abrir o `jogo-educacional-em-2d.slnx`.)
2. Compile uma vez (**Ctrl+Shift+B**): o NuGet baixa o Allegro sozinho (a pasta `packages/` não vai para o Git).
3. Para programar e testar, use **Debug | x64**.

### Gerar o instalador `.msi`
1. Instale a extensão **Microsoft Visual Studio Installer Projects 2022** (Extensões → Gerenciar Extensões).
2. Mude para **Release | x64**.
3. No Gerenciador de Soluções, botão direito em **InstaladorPixelGENETICS → Recompilar**.
4. O arquivo sai em `InstaladorPixelGENETICS\Release\InstaladorPixelGENETICS.msi`.

No Release, o Allegro vai **dentro do `.exe`** (*Static Monolith*), então o instalador não precisa das DLLs do Allegro.

---

## 📁 Estrutura

```
jogo-educacional-em-2d/          → código do jogo (main.c), imagens .png e ícone
InstaladorPixelGENETICS/         → projeto do instalador (.vdproj)
jogo-educacional-em-2d.sln       → solução do Visual Studio 2022
jogo-educacional-em-2d.slnx      → solução do Visual Studio 2026
```
