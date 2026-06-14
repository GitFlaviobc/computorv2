/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   variant.cpp                                       :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:29:25 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:29:30 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <variant>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>
#include <sstream>

// =====================================================================
//  PARTE 1 -- Componentes visuais: structs puras, sem heranca, sem vtable
//
//  Polimorfismo classico exigiria:
//    struct Componente { virtual void render() = 0; virtual ~Componente(){} };
//    struct Texto : Componente { ... };
//  Cada objeto teria um ponteiro vtable invisivel (+8 bytes), heap
//  allocation obrigatoria via new, e ownership manual ou shared_ptr.
//
//  Com variant: Texto, Botao e Imagem sao structs independentes.
//  O variant aloca o maior deles na stack e usa um discriminante
//  (indice) para saber qual tipo esta ativo. Zero vtable, zero heap.
// =====================================================================

enum class Alinhamento  { Esquerda, Centro, Direita };
enum class EstadoBotao  { Normal, Hover, Pressionado, Desabilitado };
enum class FormatoImagem{ PNG, JPEG, SVG };

std::string str(Alinhamento a) {
	switch(a){
		case Alinhamento::Esquerda: return "esq";
		case Alinhamento::Centro:   return "ctr";
		case Alinhamento::Direita:  return "dir";
	} return "";
}
std::string str(EstadoBotao e) {
	switch(e){
		case EstadoBotao::Normal:       return "normal";
		case EstadoBotao::Hover:        return "hover";
		case EstadoBotao::Pressionado:  return "press";
		case EstadoBotao::Desabilitado: return "disab";
	} return "";
}
std::string str(FormatoImagem f) {
	switch(f){
		case FormatoImagem::PNG:  return "PNG";
		case FormatoImagem::JPEG: return "JPEG";
		case FormatoImagem::SVG:  return "SVG";
	} return "";
}

// -- Componente 1: Texto -----------------------------------------------
struct Texto {
	std::string conteudo;
	int         tamanho_fonte = 14;
	Alinhamento alinhamento   = Alinhamento::Esquerda;
	bool        negrito       = false;
	bool        italico       = false;
};

// -- Componente 2: Botao -----------------------------------------------
struct Botao {
	std::string rotulo;
	int         largura   = 120;
	int         altura    = 36;
	EstadoBotao estado    = EstadoBotao::Normal;
	std::string cor_fundo = "#4A90D9";
	std::string acao      = "";
};

// -- Componente 3: Imagem ---------------------------------------------
struct Imagem {
	std::string   caminho;
	int           largura   = 200;
	int           altura    = 150;
	std::string   alt_text;
	FormatoImagem formato   = FormatoImagem::PNG;
	float         opacidade = 1.0f;
};

// -- Tipo sum: Componente e UM dos tres --------------------------------
using Componente = std::variant<Texto, Botao, Imagem>;

// =====================================================================
//  PARTE 2 -- Renderer de terminal
// =====================================================================

constexpr int W = 50;  // largura util da linha interna

std::string alinhar(const std::string& s, int w, Alinhamento a) {
	int n = static_cast<int>(s.size());
	if (n >= w) return s.substr(0, w);
	switch (a) {
		case Alinhamento::Esquerda: return s + std::string(w - n, ' ');
		case Alinhamento::Direita:  return std::string(w - n, ' ') + s;
		case Alinhamento::Centro: {
			int l = (w - n) / 2;
			return std::string(l, ' ') + s + std::string(w - n - l, ' ');
		}
	}
	return s;
}

void linha(const std::string& conteudo, const std::string& meta = "") {
	// | <conteudo padded to W> | <meta padded to 22> |
	std::string c = conteudo;
	if ((int)c.size() > W) c = c.substr(0, W);
	std::string m = meta;
	if ((int)m.size() > 22) m = m.substr(0, 22);
	std::cout << "  | " << std::left << std::setw(W) << c
			<< " | " << std::setw(22) << m << " |\n";
}

void render(const Texto& t) {
	std::string pre  = std::string(t.negrito ? "**" : "") +
					std::string(t.italico  ? "_"  : "");
	std::string suf  = std::string(t.italico  ? "_"  : "") +
					std::string(t.negrito ? "**" : "");
	std::string meta = "[txt f=" + std::to_string(t.tamanho_fonte)
					+ " " + str(t.alinhamento) + "]";
	linha(alinhar(pre + t.conteudo + suf, W, t.alinhamento), meta);
}

void render(const Botao& b) {
	bool disab = (b.estado == EstadoBotao::Desabilitado);
	bool press = (b.estado == EstadoBotao::Pressionado);
	std::string label = (disab ? "  " : "[ ") + b.rotulo + (disab ? "  " : " ]");
	std::string meta  = "[btn " + str(b.estado) + " "
					+ std::to_string(b.largura) + "x"
					+ std::to_string(b.altura)  + "]";
	std::string marker = disab ? "(dim) " : press ? "(act) " : "      ";
	linha(marker + alinhar(label, W - 6, Alinhamento::Centro), meta);
}

void render(const Imagem& img) {
	std::string meta = "[img " + str(img.formato) + " "
					+ std::to_string(img.largura) + "x"
					+ std::to_string(img.altura)  + " op="
					+ std::to_string((int)(img.opacidade * 100)) + "%]";
	std::string placeholder = "+--------------------+";
	std::string mid = "| IMG: " + img.alt_text;
	if ((int)mid.size() > 21) mid = mid.substr(0, 20) + "|";
	else mid += std::string(22 - (int)mid.size(), ' ') + "|";
	linha(placeholder);
	linha(mid, meta);
	linha("+--------------------+");
}

// =====================================================================
//  PARTE 3 -- Motor de renderizacao
// =====================================================================

// Visitor: struct com operator() para cada tipo concreto
// std::visit despacha para o correto sem if/else nem dynamic_cast
struct VisitorRender {
	void operator()(const Texto&  t) const { render(t); }
	void operator()(const Botao&  b) const { render(b); }
	void operator()(const Imagem& i) const { render(i); }
};

class TelaTerminal {
	std::string             titulo_;
	std::vector<Componente> componentes_;

public:
	explicit TelaTerminal(std::string t) : titulo_(std::move(t)) {}

	template<typename T>
	TelaTerminal& add(T&& c) {
		componentes_.emplace_back(std::forward<T>(c));
		return *this;
	}

	void renderizar() const {
		std::string sep(W + 28, '-');
		std::cout << "  +" << sep << "+\n";
		std::cout << "  |  " << std::left << std::setw(W + 26) << titulo_ << "|\n";
		std::cout << "  +" << sep << "+\n";

		for (const auto& comp : componentes_)
			std::visit(VisitorRender{}, comp);   // <-- o despacho magico

		std::cout << "  +" << sep << "+\n\n";
	}

	void estatisticas() const {
		int nt = 0, nb = 0, ni = 0;
		for (const auto& c : componentes_) {
			// index() => 0=Texto, 1=Botao, 2=Imagem (ordem da declaracao)
			switch (c.index()) {
				case 0: ++nt; break;
				case 1: ++nb; break;
				case 2: ++ni; break;
			}
		}
		std::cout << "  Componentes: " << componentes_.size() << " total"
				<< "  (Texto=" << nt
				<< "  Botao=" << nb
				<< "  Imagem=" << ni << ")\n\n";
	}
};

// =====================================================================
//  DEMO 1 -- propriedades do variant em memoria
// =====================================================================
void demo_memoria() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 1 -- variant<T...>: tamanho e discriminante\n";
	std::cout << "=====================================================\n\n";

	std::cout << "  sizeof(Texto)      = " << sizeof(Texto)      << " bytes\n";
	std::cout << "  sizeof(Botao)      = " << sizeof(Botao)      << " bytes\n";
	std::cout << "  sizeof(Imagem)     = " << sizeof(Imagem)     << " bytes\n";
	std::cout << "  sizeof(Componente) = " << sizeof(Componente)
			<< " bytes  (max dos membros + discriminante de 8 bytes)\n\n";

	Componente c = Texto{"Ola, mundo!"};
	std::cout << "  c = Texto{...}\n";
	std::cout << "  c.index()                    = " << c.index()
			<< "  (0=Texto, 1=Botao, 2=Imagem)\n";
	std::cout << "  holds_alternative<Texto>(c)  = "
			<< std::boolalpha << std::holds_alternative<Texto>(c) << "\n";
	std::cout << "  holds_alternative<Botao>(c)  = "
			<< std::holds_alternative<Botao>(c) << "\n\n";

	// Reatribuicao: destroi Texto, constroi Botao no mesmo espaco de memoria
	c = Botao{"Enviar", 120, 36, EstadoBotao::Normal, "#4A90D9", ""};
	std::cout << "  Apos c = Botao{...}:\n";
	std::cout << "  c.index()                    = " << c.index()
			<< "  (1=Botao)\n";
	std::cout << "  holds_alternative<Texto>(c)  = "
			<< std::holds_alternative<Texto>(c) << "\n";
	std::cout << "  holds_alternative<Botao>(c)  = "
			<< std::holds_alternative<Botao>(c) << "\n\n";
}

// =====================================================================
//  DEMO 2 -- tela de login
// =====================================================================
void demo_login() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 2 -- Tela de Login\n";
	std::cout << "=====================================================\n\n";

	TelaTerminal tela("LOGIN -- Sistema de Gestao");

	tela.add(Texto{"Bem-vindo! Faca seu login para continuar.",
				16, Alinhamento::Centro})
		.add(Texto{"------------------------------------------",
				12, Alinhamento::Centro})
		.add(Texto{"Usuario:", 13, Alinhamento::Esquerda, true})
		.add(Texto{"[ ___________________________ ]",
				13, Alinhamento::Centro})
		.add(Texto{"Senha:", 13, Alinhamento::Esquerda, true})
		.add(Texto{"[ ___________________________ ]",
				13, Alinhamento::Centro})
		.add(Botao{"Entrar",   160, 40, EstadoBotao::Normal,    "#2ECC71", "evt_login"})
		.add(Botao{"Cancelar", 160, 40, EstadoBotao::Hover,     "#E74C3C", "evt_cancel"})
		.add(Texto{"Esqueceu a senha?", 11, Alinhamento::Centro, false, true});

	tela.renderizar();
	tela.estatisticas();
}

// =====================================================================
//  DEMO 3 -- tela de perfil com imagens
// =====================================================================
void demo_perfil() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 3 -- Tela de Perfil com Imagem\n";
	std::cout << "=====================================================\n\n";

	TelaTerminal tela("PERFIL DO USUARIO");

	tela.add(Imagem{"avatar/carlos.png", 120, 120, "Foto de Carlos",
					FormatoImagem::PNG, 1.0f})
		.add(Texto{"Carlos Ferreira",  22, Alinhamento::Centro, true})
		.add(Texto{"Dev Backend  -  Sao Paulo, SP",
				13, Alinhamento::Centro, false, true})
		.add(Texto{"------------------------------------------",
				12, Alinhamento::Centro})
		.add(Texto{"Sobre mim:", 14, Alinhamento::Esquerda, true})
		.add(Texto{"Apaixonado por C++ e sistemas de alta perf.",
				13, Alinhamento::Esquerda})
		.add(Imagem{"banner/tech.jpg", 400, 120, "Stack tecnologica",
					FormatoImagem::JPEG, 0.85f})
		.add(Botao{"Enviar Mensagem", 160, 36,
				EstadoBotao::Normal,      "#3498DB", "evt_msg"})
		.add(Botao{"Seguir",          120, 36,
				EstadoBotao::Pressionado, "#9B59B6", "evt_follow"})
		.add(Botao{"Bloquear",        120, 36,
				EstadoBotao::Desabilitado,"#95A5A6", "evt_block"});

	tela.renderizar();
	tela.estatisticas();
}

// =====================================================================
//  DEMO 4 -- variant vs heranca virtual: custos reais
// =====================================================================
void demo_vs_polimorfismo() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 4 -- variant vs heranca virtual: custos reais\n";
	std::cout << "=====================================================\n\n";

	std::cout << "  COM HERANCA VIRTUAL (polimorfismo classico):\n"
			<< "    struct Base { virtual void render()=0; };  // +8 bytes vtable ptr\n"
			<< "    vector<unique_ptr<Base>> componentes;       // heap obrigatorio\n"
			<< "    // -> cache miss por dupla indirecao de ponteiro\n"
			<< "    // -> type erasure: perdeu o tipo concreto\n"
			<< "    // -> new/delete ou smart pointer overhead\n\n";

	std::cout << "  COM std::variant (tipo sum):\n"
			<< "    using Componente = variant<Texto,Botao,Imagem>;\n"
			<< "    vector<Componente> componentes;  // contiguo na memoria\n"
			<< "    // -> zero vtable, zero new, zero delete\n"
			<< "    // -> cache friendly: sizeof(Componente) bytes entre elementos\n"
			<< "    // -> tipo concreto sempre acessivel via get<> ou visit\n\n";

	// Prova: vector<Componente> e contiguo
	std::vector<Componente> comps;
	comps.reserve(4);
	comps.push_back(Texto{"A"});
	comps.push_back(Botao{"B", 120, 36, EstadoBotao::Normal, "#fff", ""});
	comps.push_back(Imagem{"c.png", 100, 100, "C"});
	comps.push_back(Texto{"D"});

	std::cout << "  Enderecos no vector<Componente> (sizeof=" << sizeof(Componente) << "):\n";
	const char* base = reinterpret_cast<const char*>(comps.data());
	for (std::size_t i = 0; i < comps.size(); ++i) {
		const char* ptr = reinterpret_cast<const char*>(&comps[i]);
		std::string tipo;
		switch (comps[i].index()) {
			case 0: tipo = "Texto";  break;
			case 1: tipo = "Botao";  break;
			case 2: tipo = "Imagem"; break;
		}
		std::cout << "    [" << i << "] offset +" << std::setw(4) << (ptr - base)
				<< " bytes  tipo=" << tipo << "\n";
	}
	std::cout << "  -> separados por exatamente sizeof(Componente): layout contiguo.\n\n";
}

int main() {
	demo_memoria();
	demo_login();
	demo_perfil();
	demo_vs_polimorfismo();
	return 0;
}