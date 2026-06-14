/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   visit.cpp                                         :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:31:04 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:31:09 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <variant>
#include <vector>
#include <string>
#include <functional>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <map>
#include <typeinfo>

// =====================================================================
//  PARTE 1 -- Componentes visuais (reutilizados do projeto 07)
//
//  std::visit recebe um visitor e um variant e chama o operator()
//  correto em tempo de execucao. Com o padrao overloaded{}, voce
//  passa lambdas inline sem precisar de uma struct separada.
//
//  O compilador garante EXAUSTIVIDADE: se faltar um tipo no visitor,
//  o codigo nao compila. Isso e' a vantagem central sobre if/else.
// =====================================================================

enum class Alinhamento  { Esquerda, Centro, Direita };
enum class EstadoBotao  { Normal, Hover, Pressionado, Desabilitado };
enum class FormatoImagem{ PNG, JPEG, SVG };

struct Texto {
	std::string conteudo;
	int         tamanho_fonte = 14;
	Alinhamento alinhamento   = Alinhamento::Esquerda;
	bool        negrito       = false;
};

struct Botao {
	std::string rotulo;
	int         largura = 120;
	int         altura  = 36;
	EstadoBotao estado  = EstadoBotao::Normal;
	std::string acao    = "";
};

struct Imagem {
	std::string   caminho;
	int           largura  = 200;
	int           altura   = 150;
	std::string   alt_text = "";
	FormatoImagem formato  = FormatoImagem::PNG;
	float         opacidade = 1.0f;
};

using Componente = std::variant<Texto, Botao, Imagem>;

// =====================================================================
//  PARTE 2 -- O padrao overloaded{}
//
//  C++17 nao tem suporte nativo para "visitor inline" com lambdas.
//  O padrao overloaded{} resolve isso com heranca multipla de lambdas:
//
//    template<typename... Ts>
//    struct overloaded : Ts... { using Ts::operator()...; };
//
//    template<typename... Ts>
//    overloaded(Ts...) -> overloaded<Ts...>;  // guia de deducao C++17
//
//  Uso:
//    std::visit(overloaded{
//        [](const Texto&  t){ ... },
//        [](const Botao&  b){ ... },
//        [](const Imagem& i){ ... },
//    }, componente);
// =====================================================================

template<typename... Ts>
struct overloaded : Ts... { using Ts::operator()...; };

// Guia de deducao: necessario em C++17, opcional em C++20
template<typename... Ts>
overloaded(Ts...) -> overloaded<Ts...>;

// =====================================================================
//  PARTE 3 -- Comandos: acoes que o dispatcher executa
// =====================================================================

// Resultado de uma operacao de comando
struct ResultadoComando {
	bool        ok = true;
	std::string saida;
	int         valor_int = 0;   // usado por medir_largura, etc.
};

// =====================================================================
//  PARTE 4 -- Dispatcher: cada comando e' um std::visit diferente
// =====================================================================

class DispatcherUI {
public:

	// ── Comando 1: RENDER ────────────────────────────────────────────
	// Gera a representacao textual de cada componente
	ResultadoComando render(const Componente& c) {
		std::string saida = std::visit(overloaded{

			[](const Texto& t) -> std::string {
				std::string pre  = t.negrito ? "**" : "";
				std::string suf  = t.negrito ? "**" : "";
				std::string aln;
				switch (t.alinhamento) {
					case Alinhamento::Esquerda: aln = "<<<"; break;
					case Alinhamento::Centro:   aln = "==="; break;
					case Alinhamento::Direita:  aln = ">>>"; break;
				}
				return "[TXT " + aln + " f" + std::to_string(t.tamanho_fonte)
					+ "] " + pre + t.conteudo + suf;
			},

			[](const Botao& b) -> std::string {
				std::string moldura;
				switch (b.estado) {
					case EstadoBotao::Normal:       moldura = "[ %s ]"; break;
					case EstadoBotao::Hover:        moldura = "[ %s ]"; break;
					case EstadoBotao::Pressionado:  moldura = "[>%s<]"; break;
					case EstadoBotao::Desabilitado: moldura = "( %s )"; break;
				}
				char buf[128];
				std::snprintf(buf, sizeof(buf), moldura.c_str(), b.rotulo.c_str());
				return "[BTN " + std::to_string(b.largura) + "x"
					+ std::to_string(b.altura) + "] " + buf;
			},

			[](const Imagem& i) -> std::string {
				std::string fmt;
				switch (i.formato) {
					case FormatoImagem::PNG:  fmt = "PNG";  break;
					case FormatoImagem::JPEG: fmt = "JPEG"; break;
					case FormatoImagem::SVG:  fmt = "SVG";  break;
				}
				return "[IMG " + fmt + " " + std::to_string(i.largura)
					+ "x" + std::to_string(i.altura) + " op="
					+ std::to_string((int)(i.opacidade * 100)) + "%] "
					+ "[" + i.alt_text + "]";
			}

		}, c);   // <-- o variant e' o segundo argumento de std::visit

		return {true, saida};
	}

	// ── Comando 2: MEDIR_LARGURA ─────────────────────────────────────
	// Calcula a largura logica de cada componente (pixels)
	ResultadoComando medir_largura(const Componente& c) {
		int largura = std::visit(overloaded{

			[](const Texto& t) -> int {
				// Texto: proporcional ao tamanho da fonte e numero de chars
				return static_cast<int>(t.conteudo.size()) * t.tamanho_fonte / 2;
			},

			[](const Botao& b) -> int {
				return b.largura;   // definido explicitamente
			},

			[](const Imagem& i) -> int {
				return i.largura;
			}

		}, c);

		return {true, std::to_string(largura) + "px", largura};
	}

	// ── Comando 3: SERIALIZAR_JSON ───────────────────────────────────
	// Converte cada componente para JSON minimo
	ResultadoComando serializar_json(const Componente& c) {
		std::string json = std::visit(overloaded{

			[](const Texto& t) -> std::string {
				return std::string("{\"tipo\":\"texto\"")
					+ ",\"conteudo\":\"" + t.conteudo + "\""
					+ ",\"fonte\":"      + std::to_string(t.tamanho_fonte)
					+ ",\"negrito\":"    + (t.negrito ? "true" : "false")
					+ "}";
			},

			[](const Botao& b) -> std::string {
				std::string estado;
				switch (b.estado) {
					case EstadoBotao::Normal:       estado = "normal";    break;
					case EstadoBotao::Hover:        estado = "hover";     break;
					case EstadoBotao::Pressionado:  estado = "pressed";   break;
					case EstadoBotao::Desabilitado: estado = "disabled";  break;
				}
				return std::string("{\"tipo\":\"botao\"")
					+ ",\"rotulo\":\"" + b.rotulo + "\""
					+ ",\"acao\":\""   + b.acao   + "\""
					+ ",\"estado\":\""  + estado  + "\""
					+ ",\"w\":"         + std::to_string(b.largura)
					+ ",\"h\":"         + std::to_string(b.altura)
					+ "}";
			},

			[](const Imagem& i) -> std::string {
				std::string fmt;
				switch (i.formato) {
					case FormatoImagem::PNG:  fmt = "png";  break;
					case FormatoImagem::JPEG: fmt = "jpeg"; break;
					case FormatoImagem::SVG:  fmt = "svg";  break;
				}
				return std::string("{\"tipo\":\"imagem\"")
					+ ",\"src\":\""     + i.caminho  + "\""
					+ ",\"alt\":\""     + i.alt_text + "\""
					+ ",\"formato\":\"" + fmt         + "\""
					+ ",\"w\":"         + std::to_string(i.largura)
					+ ",\"h\":"         + std::to_string(i.altura)
					+ ",\"opacity\":"   + std::to_string(i.opacidade)
					+ "}";
			}

		}, c);

		return {true, json};
	}

	// ── Comando 4: APLICAR_TEMA ──────────────────────────────────────
	// Modifica o componente conforme o tema ativo (retorna variante nova)
	// Demonstra visit com RETORNO de Componente modificado
	Componente aplicar_tema_escuro(const Componente& c) {
		return std::visit(overloaded{

			[](Texto t) -> Componente {
				// Tema escuro: aumenta contraste aumentando a fonte
				t.negrito = true;
				return t;
			},

			[](Botao b) -> Componente {
				// Botoes desabilitados ficam ainda mais opacos no tema escuro
				if (b.estado != EstadoBotao::Desabilitado)
					b.largura = static_cast<int>(b.largura * 1.1f);
				return b;
			},

			[](Imagem i) -> Componente {
				// Imagens ficam levemente mais escuras
				i.opacidade = std::min(i.opacidade, 0.85f);
				return i;
			}

		}, c);
	}

	// ── Comando 5: NOME_DO_TIPO ──────────────────────────────────────
	// Introspeccao: retorna o nome do tipo ativo no variant
	// Demonstra visit com lambda generica (auto&) -- cobre todos os tipos
	std::string nome_tipo(const Componente& c) {
		return std::visit([](const auto& x) -> std::string {
			// std::decay_t remove const/ref para comparacao de tipo
			using T = std::decay_t<decltype(x)>;
			if      constexpr (std::is_same_v<T, Texto>)  return "Texto";
			else if constexpr (std::is_same_v<T, Botao>)  return "Botao";
			else if constexpr (std::is_same_v<T, Imagem>) return "Imagem";
			else return "Desconhecido";
		}, c);
	}

	// ── Comando 6: ACESSIBILIDADE ────────────────────────────────────
	// Gera texto alternativo para leitores de tela
	ResultadoComando acessibilidade(const Componente& c) {
		std::string texto = std::visit(overloaded{

			[](const Texto& t) -> std::string {
				return "Texto: " + t.conteudo;
			},

			[](const Botao& b) -> std::string {
				std::string estado;
				if (b.estado == EstadoBotao::Desabilitado)
					estado = " (desabilitado)";
				return "Botao: " + b.rotulo + estado
					+ ", acao: " + (b.acao.empty() ? "nenhuma" : b.acao);
			},

			[](const Imagem& i) -> std::string {
				return "Imagem: " + (i.alt_text.empty()
					? "sem descricao (AVISO: adicione alt_text!)"
					: i.alt_text);
			}

		}, c);

		return {true, texto};
	}
};

// =====================================================================
//  DEMO 1 -- anatomia do overloaded{}: como funciona internamente
// =====================================================================
void demo_anatomia() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 1 -- Anatomia do overloaded{}\n";
	std::cout << "=====================================================\n\n";

	std::cout << "  O padrao overloaded{} em tres linhas:\n\n";
	std::cout << "    template<typename... Ts>\n";
	std::cout << "    struct overloaded : Ts... { using Ts::operator()...; };\n";
	std::cout << "    template<typename... Ts>\n";
	std::cout << "    overloaded(Ts...) -> overloaded<Ts...>;\n\n";

	std::cout << "  O que acontece em tempo de compilacao:\n";
	std::cout << "    overloaded{ L1, L2, L3 } cria uma struct que herda\n";
	std::cout << "    de tres lambdas e importa os tres operator().\n";
	std::cout << "    O compilador seleciona o operator() certo por\n";
	std::cout << "    OVERLOAD RESOLUTION -- o mesmo mecanismo de\n";
	std::cout << "    funcoes sobrecarregadas normais. Zero custo runtime.\n\n";

	std::cout << "  Equivalencia:\n";
	std::cout << "    // COM overloaded{} (C++17 idiomatico)\n";
	std::cout << "    std::visit(overloaded{\n";
	std::cout << "        [](const Texto&  t){ ... },\n";
	std::cout << "        [](const Botao&  b){ ... },\n";
	std::cout << "        [](const Imagem& i){ ... },\n";
	std::cout << "    }, componente);\n\n";
	std::cout << "    // SEM overloaded{} (verboso, requer struct separada)\n";
	std::cout << "    struct MeuVisitor {\n";
	std::cout << "        void operator()(const Texto&  t){ ... }\n";
	std::cout << "        void operator()(const Botao&  b){ ... }\n";
	std::cout << "        void operator()(const Imagem& i){ ... }\n";
	std::cout << "    };\n";
	std::cout << "    std::visit(MeuVisitor{}, componente);\n\n";

	std::cout << "  Garantia de EXAUSTIVIDADE:\n";
	std::cout << "    Se faltar um tipo no overloaded{}, o codigo nao compila.\n";
	std::cout << "    Adicione um quarto tipo ao variant e esqueca o lambda:\n";
	std::cout << "    -> erro de compilacao imediato. Com if/else: bug em runtime.\n\n";
}

// =====================================================================
//  DEMO 2 -- todos os comandos sobre uma tela de perfil
// =====================================================================
void demo_tela_perfil() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 2 -- Dispatcher: 6 comandos sobre tela de perfil\n";
	std::cout << "=====================================================\n\n";

	// Monta uma tela heterogenea
	std::vector<Componente> tela = {
		Texto{"Carlos Ferreira",  22, Alinhamento::Centro, true},
		Texto{"Dev Backend - SP", 13, Alinhamento::Centro, false},
		Botao{"Enviar Mensagem",  160, 36, EstadoBotao::Normal,      "evt_msg"},
		Botao{"Seguir",           120, 36, EstadoBotao::Pressionado,  "evt_follow"},
		Botao{"Bloquear",         120, 36, EstadoBotao::Desabilitado, "evt_block"},
		Imagem{"avatar.png",      120, 120, "Foto de perfil",  FormatoImagem::PNG,  1.0f},
		Imagem{"banner.jpg",      400, 120, "Banner do perfil",FormatoImagem::JPEG, 0.9f},
	};

	DispatcherUI dispatcher;

	// ── Render ────────────────────────────────────────────────────────
	std::cout << "  [RENDER]\n";
	for (const auto& c : tela) {
		auto r = dispatcher.render(c);
		std::cout << "    " << r.saida << "\n";
	}
	std::cout << "\n";

	// ── Medir larguras ────────────────────────────────────────────────
	std::cout << "  [MEDIR_LARGURA]\n";
	int largura_total = 0;
	for (const auto& c : tela) {
		auto r = dispatcher.medir_largura(c);
		std::cout << "    " << std::left << std::setw(12)
				<< dispatcher.nome_tipo(c) << " -> " << r.saida << "\n";
		largura_total += r.valor_int;
	}
	std::cout << "    " << std::string(32, '-') << "\n";
	std::cout << "    Total acumulado: " << largura_total << "px\n\n";

	// ── Acessibilidade ────────────────────────────────────────────────
	std::cout << "  [ACESSIBILIDADE]\n";
	for (const auto& c : tela) {
		auto r = dispatcher.acessibilidade(c);
		std::cout << "    " << r.saida << "\n";
	}
	std::cout << "\n";

	// ── Serializar JSON ───────────────────────────────────────────────
	std::cout << "  [SERIALIZAR_JSON]\n";
	for (const auto& c : tela) {
		auto r = dispatcher.serializar_json(c);
		std::cout << "    " << r.saida << "\n";
	}
	std::cout << "\n";

	// ── Aplicar tema escuro ───────────────────────────────────────────
	std::cout << "  [APLICAR_TEMA_ESCURO]\n";
	std::cout << "  Antes:\n";
	for (const auto& c : tela) {
		auto r = dispatcher.render(c);
		std::cout << "    " << r.saida << "\n";
	}
	std::cout << "  Depois:\n";
	std::vector<Componente> tela_escura;
	for (const auto& c : tela)
		tela_escura.push_back(dispatcher.aplicar_tema_escuro(c));
	for (const auto& c : tela_escura) {
		auto r = dispatcher.render(c);
		std::cout << "    " << r.saida << "\n";
	}
	std::cout << "\n";
}

// =====================================================================
//  DEMO 3 -- visit com dois variants simultaneos (visit binario)
// =====================================================================
void demo_visit_binario() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 3 -- std::visit com DOIS variants (combinacao)\n";
	std::cout << "=====================================================\n\n";

	std::cout << "  std::visit aceita N variants: visit(visitor, v1, v2, ...)\n";
	std::cout << "  O operator() recebe um argumento por variant.\n";
	std::cout << "  Combinacoes: 3 tipos x 3 tipos = 9 pares possiveis.\n\n";

	// Verifica se dois componentes sao "compativeis" para layout lado a lado
	auto compativel = [](const Componente& a, const Componente& b) -> std::string {
		return std::visit(overloaded{

			// Texto ao lado de Texto: ok se mesma fonte
			[](const Texto& ta, const Texto& tb) -> std::string {
				return ta.tamanho_fonte == tb.tamanho_fonte
					? "ok (mesma fonte)"
					: "aviso (fontes diferentes: "
					+ std::to_string(ta.tamanho_fonte) + " vs "
					+ std::to_string(tb.tamanho_fonte) + ")";
			},

			// Botao ao lado de Botao: ok
			[](const Botao& ba, const Botao& bb) -> std::string {
				(void)ba; (void)bb;
				return "ok (botoes lado a lado)";
			},

			// Imagem ao lado de Imagem: aviso se tamanhos diferentes
			[](const Imagem& ia, const Imagem& ib) -> std::string {
				return ia.altura == ib.altura
					? "ok (mesma altura)"
					: "aviso (alturas diferentes: "
					+ std::to_string(ia.altura) + " vs "
					+ std::to_string(ib.altura) + "px)";
			},

			// Qualquer outro par: usa lambda generica como fallback
			[](const auto& x, const auto& y) -> std::string {
				(void)x; (void)y;
				return "combinacao heterogenea -- verificar layout";
			}

		}, a, b);   // <-- DOIS variants passados para um unico visit
	};

	std::vector<Componente> comps = {
		Texto{"Titulo",  20, Alinhamento::Esquerda},
		Texto{"Subtit.", 14, Alinhamento::Esquerda},
		Texto{"Rodape",  14, Alinhamento::Centro},
		Botao{"OK",      80, 32, EstadoBotao::Normal, "ok"},
		Botao{"Cancel",  80, 32, EstadoBotao::Normal, "cancel"},
		Imagem{"a.png", 200, 150, "A", FormatoImagem::PNG},
		Imagem{"b.jpg", 200, 120, "B", FormatoImagem::JPEG},
	};

	DispatcherUI disp;

	// Verifica pares adjacentes
	std::cout << "  Compatibilidade de pares adjacentes:\n";
	for (std::size_t i = 0; i + 1 < comps.size(); i += 2) {
		std::string ta = disp.nome_tipo(comps[i]);
		std::string tb = disp.nome_tipo(comps[i+1]);
		std::string res = compativel(comps[i], comps[i+1]);
		std::cout << "    " << std::left
				<< std::setw(8) << ta << " + "
				<< std::setw(8) << tb << " -> " << res << "\n";
	}
	std::cout << "\n";
}

// =====================================================================
//  DEMO 4 -- visit como pipeline: encadeia transformacoes
// =====================================================================
void demo_pipeline() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 4 -- Pipeline de transformacoes via std::visit\n";
	std::cout << "=====================================================\n\n";

	// Cada etapa e' um visit que transforma o componente
	using Transformacao = std::function<Componente(const Componente&)>;

	DispatcherUI disp;

	// Etapa 1: aplica tema escuro
	Transformacao etapa_tema = [&disp](const Componente& c) {
		return disp.aplicar_tema_escuro(c);
	};

	// Etapa 2: normaliza larguras (todos os botoes ficam com mesma largura)
	Transformacao etapa_normalizar = [](const Componente& c) -> Componente {
		return std::visit(overloaded{
			[](Botao b) -> Componente { b.largura = 140; return b; },
			[](const auto& x) -> Componente { return x; }   // passthrough
		}, c);
	};

	// Etapa 3: adiciona sufixo de debug ao texto
	Transformacao etapa_debug = [](const Componente& c) -> Componente {
		return std::visit(overloaded{
			[](Texto t) -> Componente {
				t.conteudo += " [dbg]";
				return t;
			},
			[](const auto& x) -> Componente { return x; }
		}, c);
	};

	std::vector<Componente> tela = {
		Texto{"Dashboard",     18, Alinhamento::Centro, false},
		Botao{"Salvar",        100, 36, EstadoBotao::Normal,    "save"},
		Botao{"Exportar",      130, 36, EstadoBotao::Normal,    "export"},
		Imagem{"logo.svg",     80,  40, "Logo",  FormatoImagem::SVG, 1.0f},
	};

	// Aplica o pipeline na ordem
	std::vector<Transformacao> pipeline = {etapa_tema, etapa_normalizar, etapa_debug};

	std::cout << "  Entrada:\n";
	for (const auto& c : tela)
		std::cout << "    " << disp.render(c).saida << "\n";

	for (std::size_t etapa = 0; etapa < pipeline.size(); ++etapa) {
		for (auto& c : tela)
			c = pipeline[etapa](c);

		std::string nomes[] = {"tema_escuro", "normalizar_botoes", "debug_texto"};
		std::cout << "\n  Apos etapa " << (etapa+1) << " (" << nomes[etapa] << "):\n";
		for (const auto& c : tela)
			std::cout << "    " << disp.render(c).saida << "\n";
	}
	std::cout << "\n";
}

int main() {
	demo_anatomia();
	demo_tela_perfil();
	demo_visit_binario();
	demo_pipeline();
	return 0;
}