/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   transform.cpp                                     :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:32:55 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:33:04 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <algorithm>
#include <vector>
#include <string>
#include <cctype>
#include <numeric>
#include <iterator>
#include <functional>
#include <iomanip>
#include <sstream>

// =====================================================================
//  CONCEITO CENTRAL
//
//  std::transform aplica uma funcao a cada elemento de um range e
//  escreve o resultado num range de saida. Duas assinaturas:
//
//  Unaria:  transform(first, last, out, unary_op)
//           out[i] = unary_op(in[i])
//
//  Binaria: transform(f1, l1, f2, out, binary_op)
//           out[i] = binary_op(in1[i], in2[i])
//
//  "Sem loops explicitos" significa: a logica de iteracao fica com a
//  STL, voce so descreve O QUE fazer com cada elemento.
//  Resultado: codigo declarativo, testavel por etapa, componivel.
// =====================================================================

// =====================================================================
//  PARTE 1 -- Primitivas de transformacao (funcoes puras, sem estado)
// =====================================================================

// Converte um char para uppercase
char to_upper(char c) {
	return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
}

// Converte um char para lowercase
char to_lower(char c) {
	return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

// Remove espacos a esquerda (ltrim) -- retorna nova string
std::string ltrim(std::string s) {
	s.erase(s.begin(),
			std::find_if(s.begin(), s.end(),
				[](unsigned char c){ return !std::isspace(c); }));
	return s;
}

// Remove espacos a direita (rtrim)
std::string rtrim(std::string s) {
	s.erase(std::find_if(s.rbegin(), s.rend(),
				[](unsigned char c){ return !std::isspace(c); }).base(),
			s.end());
	return s;
}

// Trim completo
std::string trim(std::string s) {
	return ltrim(rtrim(std::move(s)));
}

// Collapsa espacos multiplos em um unico espaco
std::string colapsar_espacos(const std::string& s) {
	std::string out;
	out.reserve(s.size());
	bool espaco_anterior = false;
	for (unsigned char c : s) {
		if (std::isspace(c)) {
			if (!espaco_anterior) { out += ' '; espaco_anterior = true; }
		} else {
			out += static_cast<char>(c);
			espaco_anterior = false;
		}
	}
	return out;
}

// Remove caracteres nao-ASCII (> 127)
std::string remover_nao_ascii(std::string s) {
	s.erase(std::remove_if(s.begin(), s.end(),
		[](unsigned char c){ return c > 127; }), s.end());
	return s;
}

// Remove pontuacao
std::string remover_pontuacao(std::string s) {
	s.erase(std::remove_if(s.begin(), s.end(),
		[](unsigned char c){ return std::ispunct(c); }), s.end());
	return s;
}

// =====================================================================
//  PARTE 2 -- Pipeline: composicao de transformacoes
//
//  Um pipeline e' uma sequencia de funcoes onde a saida de uma e'
//  a entrada da proxima. Em C++17 implementamos com std::transform
//  e funcoes que retornam string (facilitam encadeamento).
// =====================================================================

// Etapa do pipeline: nome + funcao de transformacao
struct Etapa {
	std::string                        nome;
	std::function<std::string(std::string)> fn;
};

// Aplica uma sequencia de etapas a uma string, registrando cada passo
struct ResultadoPipeline {
	std::vector<std::pair<std::string,std::string>> passos;  // (etapa, valor)

	void adicionar(const std::string& etapa, const std::string& valor) {
		passos.push_back({etapa, valor});
	}

	void imprimir() const {
		for (const auto& [etapa, valor] : passos) {
			std::cout << "    " << std::left << std::setw(22) << etapa
					<< "-> \"" << valor << "\"\n";
		}
	}
};

class PipelineHigienizacao {
	std::vector<Etapa> etapas_;

public:
	PipelineHigienizacao& adicionar(std::string nome,
									std::function<std::string(std::string)> fn) {
		etapas_.push_back({std::move(nome), std::move(fn)});
		return *this;
	}

	// Processa uma string registrando cada passo
	ResultadoPipeline processar_verbose(const std::string& entrada) const {
		ResultadoPipeline r;
		r.adicionar("entrada", entrada);
		std::string atual = entrada;
		for (const auto& etapa : etapas_) {
			atual = etapa.fn(atual);
			r.adicionar(etapa.nome, atual);
		}
		return r;
	}

	// Processa uma string (versao rapida, sem log)
	std::string processar(std::string entrada) const {
		for (const auto& etapa : etapas_)
			entrada = etapa.fn(std::move(entrada));
		return entrada;
	}

	// Processa um vector inteiro com std::transform -- o nucleo do projeto
	std::vector<std::string> processar_colecao(
			const std::vector<std::string>& entrada) const {
		std::vector<std::string> saida;
		saida.reserve(entrada.size());

		// std::transform: aplica processar() a cada elemento
		// sem loop explicito -- STL itera, nos declaramos o que fazer
		std::transform(
			entrada.begin(), entrada.end(),   // range de entrada
			std::back_inserter(saida),         // range de saida (crescente)
			[this](const std::string& s) {     // operacao unaria
				return processar(s);
			});

		return saida;
	}

	int num_etapas() const { return static_cast<int>(etapas_.size()); }
};

// =====================================================================
//  DEMO 1 -- std::transform em chars: uppercase sem loop
// =====================================================================
void demo_transform_char() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 1 -- std::transform em chars: uppercase\n";
	std::cout << "=====================================================\n\n";

	std::string entrada = "Hello, World! Bem-vindo ao C++17.";

	// Transformacao IN-PLACE: src == dst (permitido pelo padrao)
	std::string upper = entrada;
	std::transform(upper.begin(), upper.end(),
				upper.begin(),   // dst == src: in-place
				to_upper);

	std::string lower = entrada;
	std::transform(lower.begin(), lower.end(),
				lower.begin(),
				to_lower);

	std::cout << "  entrada : \"" << entrada << "\"\n";
	std::cout << "  upper   : \"" << upper   << "\"\n";
	std::cout << "  lower   : \"" << lower   << "\"\n\n";

	// Comparacao: loop explicito vs transform
	std::cout << "  Loop explicito (equivalente):\n";
	std::cout << "    for (char& c : s) c = toupper(c);\n\n";
	std::cout << "  std::transform:\n";
	std::cout << "    transform(s.begin(), s.end(), s.begin(), to_upper);\n\n";
	std::cout << "  Diferenca: transform e' componivel em pipelines,\n";
	std::cout << "  paralelizavel com std::execution::par (C++17),\n";
	std::cout << "  e declara INTENCAO em vez de mecanismo.\n\n";

	// Transformacao para vector<int>: ASCII codes
	std::cout << "  Transformacao de tipo: string -> vector<int> (ASCII):\n";
	std::string palavra = "move";
	std::vector<int> ascii;
	ascii.reserve(palavra.size());
	std::transform(palavra.begin(), palavra.end(),
				std::back_inserter(ascii),
				[](char c){ return static_cast<int>(c); });

	std::cout << "  \"" << palavra << "\" -> [";
	for (std::size_t i = 0; i < ascii.size(); ++i)
		std::cout << ascii[i] << (i+1 < ascii.size() ? ", " : "");
	std::cout << "]\n\n";
}

// =====================================================================
//  DEMO 2 -- transform binario: combina dois ranges
// =====================================================================
void demo_transform_binario() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 2 -- std::transform binario: dois ranges\n";
	std::cout << "=====================================================\n\n";

	// Merge de campos: prefixo + sufixo
	std::vector<std::string> nomes    = {"ana",     "carlos", "elena"};
	std::vector<std::string> dominios = {"gmail.com","hotmail.com","outlook.com"};
	std::vector<std::string> emails;
	emails.reserve(nomes.size());

	// transform binario: combina nomes[i] e dominios[i]
	std::transform(
		nomes.begin(),    nomes.end(),
		dominios.begin(),
		std::back_inserter(emails),
		[](const std::string& nome, const std::string& dominio) {
			return nome + "@" + dominio;
		});

	std::cout << "  Montagem de emails (transform binario):\n";
	for (std::size_t i = 0; i < emails.size(); ++i)
		std::cout << "    " << std::left << std::setw(10) << nomes[i]
				<< " + " << std::setw(15) << dominios[i]
				<< " -> " << emails[i] << "\n";
	std::cout << "\n";

	// Diferenca de strings: destaca campos que mudaram entre versoes
	std::vector<std::string> v1 = {"nome: Ana",   "cidade: SP",   "plano: basic"};
	std::vector<std::string> v2 = {"nome: Ana",   "cidade: RJ",   "plano: pro"  };
	std::vector<std::string> diff;
	diff.reserve(v1.size());

	std::transform(
		v1.begin(), v1.end(),
		v2.begin(),
		std::back_inserter(diff),
		[](const std::string& a, const std::string& b) -> std::string {
			return a == b ? "  " + a : "* " + a + " -> " + b;
		});

	std::cout << "  Diff entre versoes (transform binario):\n";
	for (const auto& d : diff)
		std::cout << "    " << d << "\n";
	std::cout << "\n";
}

// =====================================================================
//  DEMO 3 -- pipeline completo sobre colecao de strings sujas
// =====================================================================
void demo_pipeline_colecao() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 3 -- Pipeline de higienizacao sobre colecao\n";
	std::cout << "=====================================================\n\n";

	// Monta o pipeline de higienizacao
	PipelineHigienizacao pipeline;
	pipeline
		.adicionar("trim",            [](std::string s){ return trim(std::move(s)); })
		.adicionar("colapsar_espacos",[](std::string s){ return colapsar_espacos(s); })
		.adicionar("remover_non_ascii",[](std::string s){ return remover_nao_ascii(std::move(s)); })
		.adicionar("uppercase",       [](std::string s){
			std::transform(s.begin(), s.end(), s.begin(), to_upper);
			return s;
		});

	std::cout << "  Pipeline: " << pipeline.num_etapas() << " etapas\n";
	std::cout << "    trim -> colapsar_espacos -> remover_non_ascii -> uppercase\n\n";

	// Strings de entrada sujas (vindas de formulario ou arquivo)
	std::vector<std::string> entradas = {
		"  joao silva  ",
		"\tpedro   alves\t",
		"  ANA   LIMA  ",
		"   carlos    ruas   ",
		"  elena   cruz  ",
		"  bruno  melo  ",
	};

	// Processa o batch inteiro com um unico std::transform
	auto saidas = pipeline.processar_colecao(entradas);

	std::cout << "  Resultado (transform sobre " << entradas.size()
			<< " strings):\n\n";
	std::cout << "    " << std::left
			<< std::setw(30) << "ENTRADA"
			<< "-> SAIDA\n";
	std::cout << "    " << std::string(55, '-') << "\n";
	for (std::size_t i = 0; i < entradas.size(); ++i) {
		std::cout << "    " << std::setw(30)
				<< ("\"" + entradas[i] + "\"")
				<< "-> \"" << saidas[i] << "\"\n";
	}
	std::cout << "\n";

	// Mostra passo a passo para uma entrada especifica
	std::cout << "  Passo a passo para \"  ANA   LIMA  \":\n";
	auto resultado = pipeline.processar_verbose("  ANA   LIMA  ");
	resultado.imprimir();
	std::cout << "\n";
}

// =====================================================================
//  DEMO 4 -- transform para aggregacao e projecao
// =====================================================================
void demo_projecao_aggregacao() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 4 -- Projecao e aggregacao com transform\n";
	std::cout << "=====================================================\n\n";

	struct Produto {
		std::string nome;
		double      preco;
		int         quantidade;
	};

	std::vector<Produto> estoque = {
		{"notebook",  3500.00, 12},
		{"teclado",    250.50,  8},
		{"monitor",   1800.00,  5},
		{"mouse",       89.90, 20},
		{"headset",    420.00,  7},
	};

	// Projecao: extrai nomes em uppercase
	std::vector<std::string> nomes_upper;
	nomes_upper.reserve(estoque.size());
	std::transform(estoque.begin(), estoque.end(),
				std::back_inserter(nomes_upper),
				[](const Produto& p) {
					std::string n = p.nome;
					std::transform(n.begin(), n.end(), n.begin(), to_upper);
					return n;
				});

	std::cout << "  Nomes em uppercase (projecao):\n    ";
	for (std::size_t i = 0; i < nomes_upper.size(); ++i)
		std::cout << nomes_upper[i] << (i+1 < nomes_upper.size() ? ", " : "");
	std::cout << "\n\n";

	// Projecao: calcula valor total por produto
	std::vector<double> valores_totais;
	valores_totais.reserve(estoque.size());
	std::transform(estoque.begin(), estoque.end(),
				std::back_inserter(valores_totais),
				[](const Produto& p){ return p.preco * p.quantidade; });

	std::cout << "  Valor total por produto (projecao):\n";
	for (std::size_t i = 0; i < estoque.size(); ++i)
		std::cout << "    " << std::left << std::setw(12) << estoque[i].nome
				<< " R$ " << std::fixed << std::setprecision(2)
				<< valores_totais[i] << "\n";

	// Aggregacao: soma com std::accumulate (complemento natural do transform)
	double total = std::accumulate(valores_totais.begin(), valores_totais.end(), 0.0);
	std::cout << "    " << std::string(28, '-') << "\n";
	std::cout << "    " << std::left << std::setw(12) << "TOTAL"
			<< " R$ " << total << "\n\n";

	// Projecao booleana: quais produtos estao com estoque baixo?
	std::vector<bool> estoque_baixo;
	estoque_baixo.reserve(estoque.size());
	std::transform(estoque.begin(), estoque.end(),
				std::back_inserter(estoque_baixo),
				[](const Produto& p){ return p.quantidade < 8; });

	std::cout << "  Estoque baixo (quantidade < 8):\n";
	for (std::size_t i = 0; i < estoque.size(); ++i)
		if (estoque_baixo[i])
			std::cout << "    ALERTA: " << estoque[i].nome
					<< " (" << estoque[i].quantidade << " unidades)\n";
	std::cout << "\n";
}

// =====================================================================
//  DEMO 5 -- transform vs loop: legibilidade e intencao
// =====================================================================
void demo_transform_vs_loop() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 5 -- transform vs loop: comparacao direta\n";
	std::cout << "=====================================================\n\n";

	std::vector<std::string> palavras = {"  hello  ", "  world  ", "  cpp17  "};

	// Loop explicito
	std::vector<std::string> resultado_loop;
	resultado_loop.reserve(palavras.size());
	for (const auto& p : palavras) {
		std::string s = trim(p);
		std::transform(s.begin(), s.end(), s.begin(), to_upper);
		resultado_loop.push_back(std::move(s));
	}

	// transform: declara intencao, STL itera
	std::vector<std::string> resultado_transform;
	resultado_transform.reserve(palavras.size());
	std::transform(palavras.begin(), palavras.end(),
				std::back_inserter(resultado_transform),
				[](std::string s) {
					s = trim(std::move(s));
					std::transform(s.begin(), s.end(), s.begin(), to_upper);
					return s;
				});

	std::cout << "  Ambos produzem o mesmo resultado:\n";
	for (std::size_t i = 0; i < palavras.size(); ++i)
		std::cout << "    \"" << palavras[i] << "\""
				<< " -> loop: \"" << resultado_loop[i] << "\""
				<< "  transform: \"" << resultado_transform[i] << "\"\n";
	std::cout << "\n";

	std::cout << "  Quando preferir transform sobre loop:\n";
	std::cout << "    1. Transformacao elemento a elemento (1:1)\n";
	std::cout << "    2. Possibilidade de paralelismo futuro (execution policy)\n";
	std::cout << "    3. Composicao em pipelines declarativos\n";
	std::cout << "    4. Codigo mais testavel: funcao pura + range separados\n\n";

	std::cout << "  Quando preferir loop:\n";
	std::cout << "    1. Logica com break/continue/early return\n";
	std::cout << "    2. Acesso ao indice i e ao elemento anterior\n";
	std::cout << "    3. Acumulacao com estado complexo entre elementos\n\n";
}

int main() {
	demo_transform_char();
	demo_transform_binario();
	demo_pipeline_colecao();
	demo_projecao_aggregacao();
	demo_transform_vs_loop();
	return 0;
}