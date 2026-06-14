/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   stringview.cpp                                    :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:33:34 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:33:35 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <string_view>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <chrono>
#include <cstring>

// =====================================================================
//  CONCEITO CENTRAL
//
//  std::string_view e' um par (const char* ptr, size_t len).
//  Aponta para memoria ja existente -- nunca aloca, nunca copia.
//  sizeof(string_view) == 16 bytes em 64-bit (dois campos).
//
//  Consequencia: string_view e' baratissima de criar e passar.
//  Custo de copia de string_view == copia de dois inteiros.
//
//  PERIGO: string_view nao possui a memoria. Se a string original
//  for destruida, a string_view aponta para lixo (dangling).
//  Toda a analise de lifetime do projeto gira em torno disso.
// =====================================================================

using Clock  = std::chrono::high_resolution_clock;
using Micros = std::chrono::duration<double, std::micro>;

// =====================================================================
//  PARTE 1 -- Tokenizador sem alocacao
//
//  Retorna views para substrings da string ORIGINAL.
//  Nenhum byte e' copiado -- cada token e' apenas (ptr, len).
// =====================================================================

// Divide por delimitador simples -- zero alocacoes
std::vector<std::string_view> split(std::string_view sv, char delim = ' ') {
	std::vector<std::string_view> tokens;
	// reserve estimado: evita realocacoes do vector em si
	tokens.reserve(std::count(sv.begin(), sv.end(), delim) + 1);

	std::size_t inicio = 0;
	while (true) {
		std::size_t pos = sv.find(delim, inicio);
		if (pos == std::string_view::npos) {
			if (inicio < sv.size())
				tokens.push_back(sv.substr(inicio));   // substr retorna string_view!
			break;
		}
		if (pos > inicio)
			tokens.push_back(sv.substr(inicio, pos - inicio));
		inicio = pos + 1;
	}
	return tokens;
}

// Variante: divide por qualquer char em delimiters
std::vector<std::string_view> split_any(std::string_view sv,
										std::string_view delimiters) {
	std::vector<std::string_view> tokens;
	std::size_t inicio = 0;
	while (inicio < sv.size()) {
		std::size_t pos = sv.find_first_of(delimiters, inicio);
		if (pos == std::string_view::npos) {
			tokens.push_back(sv.substr(inicio));
			break;
		}
		if (pos > inicio)
			tokens.push_back(sv.substr(inicio, pos - inicio));
		inicio = pos + 1;
	}
	return tokens;
}

// trim sem alocacao -- retorna subview da original
std::string_view trim_view(std::string_view sv) {
	// Remove espacos do inicio
	while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.front())))
		sv.remove_prefix(1);
	// Remove espacos do fim
	while (!sv.empty() && std::isspace(static_cast<unsigned char>(sv.back())))
		sv.remove_suffix(1);
	return sv;
}

// starts_with / ends_with (C++20 tem nativos; aqui manual para C++17)
bool starts_with(std::string_view sv, std::string_view prefix) {
	return sv.size() >= prefix.size() &&
		sv.substr(0, prefix.size()) == prefix;
}

bool ends_with(std::string_view sv, std::string_view suffix) {
	return sv.size() >= suffix.size() &&
		sv.substr(sv.size() - suffix.size()) == suffix;
}

// =====================================================================
//  DEMO 1 -- anatomia da string_view: ponteiro e tamanho
// =====================================================================
void demo_anatomia() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 1 -- Anatomia: string_view e' (ptr, len)\n";
	std::cout << "=====================================================\n\n";

	std::string original = "Hello, World! Bem-vindo ao C++17.";

	// string_view aponta para o buffer INTERNO de 'original'
	std::string_view sv = original;

	std::cout << "  original.data()  = "
			<< static_cast<const void*>(original.data()) << "\n";
	std::cout << "  sv.data()        = "
			<< static_cast<const void*>(sv.data())
			<< "  <- MESMO endereco\n";
	std::cout << "  sv.size()        = " << sv.size() << "\n";
	std::cout << "  sizeof(sv)       = " << sizeof(sv)
			<< " bytes  (ptr + len)\n";
	std::cout << "  sizeof(original) = " << sizeof(original)
			<< " bytes  (SSO buffer + size + capacity)\n\n";

	// substr retorna OUTRA string_view -- sem copia
	std::string_view sub = sv.substr(7, 5);   // "World"
	std::cout << "  sv.substr(7, 5)  = \"" << sub << "\"\n";
	std::cout << "  sub.data()       = "
			<< static_cast<const void*>(sub.data())
			<< "  <- original + 7 bytes\n";
	std::cout << "  sub.size()       = " << sub.size() << "\n\n";

	// remove_prefix / remove_suffix: ajusta ptr e len sem tocar dados
	std::string_view sv2 = "  texto com espacos  ";
	std::cout << "  Antes trim_view: \"" << sv2 << "\"\n";
	sv2 = trim_view(sv2);
	std::cout << "  Apos  trim_view: \"" << sv2 << "\"\n";
	std::cout << "  (zero bytes copiados -- apenas ptr e len ajustados)\n\n";

	// Comparacao: string_view vs string para passagem de parametro
	std::cout << "  Custo de passar por parametro:\n";
	std::cout << "    void f(const std::string& s)  -> pode alocar (conv. de char*)\n";
	std::cout << "    void f(std::string_view sv)   -> zero alocacao, zero copia\n";
	std::cout << "    string_view aceita: string, char*, literal, substr\n\n";
}

// =====================================================================
//  DEMO 2 -- tokenizador: prova de zero alocacao via enderecos
// =====================================================================
void demo_tokenizador() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 2 -- Tokenizador: prova de zero alocacao\n";
	std::cout << "=====================================================\n\n";

	std::string frase = "the quick brown fox jumps over the lazy dog";
	const char* base  = frase.data();   // endereco base para calcular offsets

	std::cout << "  Frase original:\n";
	std::cout << "  \"" << frase << "\"\n";
	std::cout << "  base = " << static_cast<const void*>(base) << "\n\n";

	auto tokens = split(frase);

	std::cout << "  Tokens (" << tokens.size() << ") -- sem nenhuma copia:\n\n";
	std::cout << "  " << std::left
			<< std::setw(4)  << "#"
			<< std::setw(12) << "token"
			<< std::setw(8)  << "offset"
			<< std::setw(6)  << "len"
			<< "ptr == base+offset?\n";
	std::cout << "  " << std::string(48, '-') << "\n";

	for (std::size_t i = 0; i < tokens.size(); ++i) {
		std::ptrdiff_t offset = tokens[i].data() - base;
		bool correto = (base + offset == tokens[i].data());
		std::cout << "  " << std::setw(4)  << i
				<< std::setw(12) << tokens[i]
				<< std::setw(8)  << offset
				<< std::setw(6)  << tokens[i].size()
				<< (correto ? "sim" : "NAO") << "\n";
	}
	std::cout << "\n  Cada token e' apenas (base + offset, len).\n";
	std::cout << "  Zero bytes copiados para criar os " << tokens.size()
			<< " tokens.\n\n";

	// Demonstra split_any
	std::string csv = "nome:Carlos,cidade:SP;plano:pro";
	std::cout << "  split_any(\"" << csv << "\", \":,;\"):\n";
	auto partes = split_any(csv, ":,;");
	for (auto p : partes)
		std::cout << "    \"" << p << "\"\n";
	std::cout << "\n";
}

// =====================================================================
//  DEMO 3 -- analise de lifetime: os tres perigos
// =====================================================================
void demo_lifetime() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 3 -- Analise de lifetime: perigos e solucoes\n";
	std::cout << "=====================================================\n\n";

	// ── PERIGO 1: string temporaria ──────────────────────────────────
	std::cout << "  PERIGO 1 -- View de temporario:\n\n";
	std::cout << "    std::string_view sv = std::string(\"temporario\");\n";
	std::cout << "    // string temporaria destruida ao fim da expressao\n";
	std::cout << "    // sv.data() aponta para memoria liberada!\n";
	std::cout << "    // -> undefined behavior ao usar sv\n\n";
	std::cout << "  SOLUCAO: garanta que a string original viva mais que a view.\n\n";
	{
		// Correto: original vive no mesmo escopo que a view
		std::string original = "string com lifetime controlado";
		std::string_view sv  = original;   // ok: original vive alem de sv
		std::cout << "    Correto: string no mesmo escopo: \""
				<< sv.substr(0, 6) << "...\"\n\n";
	}

	// ── PERIGO 2: string realocada invalida a view ────────────────────
	std::cout << "  PERIGO 2 -- Realloc invalida a view:\n\n";
	{
		std::string s = "texto inicial";
		std::string_view sv = s;
		const char* ptr_antes = sv.data();

		std::cout << "    s.data() antes realloc = "
				<< static_cast<const void*>(ptr_antes) << "\n";
		std::cout << "    sv.data()              = "
				<< static_cast<const void*>(sv.data()) << "\n";

		// push_back pode realocar o buffer interno da string!
		s += " com mais texto suficiente para forcar realloc do buffer interno";

		std::cout << "    s.data() apos realloc  = "
				<< static_cast<const void*>(s.data()) << "\n";
		std::cout << "    sv.data() ainda aponta = "
				<< static_cast<const void*>(sv.data())
				<< "  <- DANGLING se realocou!\n";
		bool realocou = (s.data() != ptr_antes);
		std::cout << "    Buffer realocou?        = "
				<< std::boolalpha << realocou << "\n\n";
		std::cout << "  SOLUCAO: nao modifique a string enquanto existir view dela.\n\n";
	}

	// ── PERIGO 3: view retornada de funcao com string local ──────────
	std::cout << "  PERIGO 3 -- View de string local retornada:\n\n";
	std::cout << "    // ERRADO:\n";
	std::cout << "    std::string_view pegar_nome() {\n";
	std::cout << "        std::string nome = \"Carlos\"; // local!\n";
	std::cout << "        return nome;                  // view de local!\n";
	std::cout << "    }                                  // nome destruido aqui\n";
	std::cout << "    // -> dangling view ao retornar\n\n";
	std::cout << "    // CORRETO: retorne string ou receba a string de fora:\n";
	std::cout << "    std::string_view trim_view(std::string_view sv) {\n";
	std::cout << "        // sv ja aponta para memoria do chamador\n";
	std::cout << "        sv.remove_prefix(...);\n";
	std::cout << "        return sv; // ok: ainda aponta para memoria do chamador\n";
	std::cout << "    }\n\n";

	// ── REGRA GERAL ───────────────────────────────────────────────────
	std::cout << "  REGRA: string_view e' segura se e somente se:\n";
	std::cout << "    a) A string DONA vive mais que a view, E\n";
	std::cout << "    b) A string DONA nao e' modificada enquanto a view existe.\n\n";
}

// =====================================================================
//  DEMO 4 -- benchmark: string_view vs string em funcoes
// =====================================================================
void demo_benchmark() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 4 -- Benchmark: string_view vs string\n";
	std::cout << "=====================================================\n\n";

	const int N = 500'000;
	std::string texto(200, 'x');   // string de 200 chars

	// Funcao que recebe const string& -- pode forcar copia em alguns casos
	auto contar_str = [](const std::string& s) -> std::size_t {
		std::size_t n = 0;
		for (char c : s) if (c == 'x') ++n;
		return n;
	};

	// Funcao que recebe string_view -- nunca aloca
	auto contar_sv = [](std::string_view sv) -> std::size_t {
		std::size_t n = 0;
		for (char c : sv) if (c == 'x') ++n;
		return n;
	};

	volatile std::size_t sink = 0;

	// Benchmark com string
	auto t0 = Clock::now();
	for (int i = 0; i < N; ++i) sink += contar_str(texto);
	auto t1 = Clock::now();
	double t_str = Micros(t1 - t0).count();

	// Benchmark com string_view
	auto t2 = Clock::now();
	for (int i = 0; i < N; ++i) sink += contar_sv(texto);
	auto t3 = Clock::now();
	double t_sv = Micros(t3 - t2).count();

	// Benchmark mais revelador: passagem de literal de char
	// const string& de "literal" ALOCA uma string temporaria
	// string_view de "literal" -- zero alocacao
	auto t4 = Clock::now();
	for (int i = 0; i < N; ++i) sink += contar_str("literal_que_forca_alocacao_xx");
	auto t5 = Clock::now();
	double t_str_lit = Micros(t5 - t4).count();

	auto t6 = Clock::now();
	for (int i = 0; i < N; ++i) sink += contar_sv("literal_que_nao_aloca_xx");
	auto t7 = Clock::now();
	double t_sv_lit = Micros(t7 - t6).count();

	std::cout << std::fixed << std::setprecision(1);
	std::cout << "  " << N/1000 << "k chamadas com string de 200 chars:\n\n";
	std::cout << "    const string& (de string)  : "
			<< std::setw(10) << t_str     << " us\n";
	std::cout << "    string_view   (de string)  : "
			<< std::setw(10) << t_sv      << " us\n\n";
	std::cout << "    const string& (de literal) : "
			<< std::setw(10) << t_str_lit << " us  <- aloca temp!\n";
	std::cout << "    string_view   (de literal) : "
			<< std::setw(10) << t_sv_lit  << " us  <- zero alloc\n\n";
	std::cout << "  Speedup (literal): "
			<< std::setprecision(1) << t_str_lit / t_sv_lit << "x\n\n";
}

// =====================================================================
//  DEMO 5 -- parser de linhas CSV sem alocacao
// =====================================================================
void demo_parser_csv() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 5 -- Parser CSV sem alocacao de strings\n";
	std::cout << "=====================================================\n\n";

	// Simula linhas de arquivo CSV ja na memoria
	const std::string_view dados = R"(id,nome,cidade,valor
1,Carlos Ferreira,Sao Paulo,3500.00
2,Ana Lima,Rio de Janeiro,2800.50
3,Pedro Alves,Curitiba,4200.75
4,Elena Cruz,Belo Horizonte,3100.00)";

	std::cout << "  CSV em memoria (" << dados.size() << " bytes, zero copias):\n\n";

	// Divide em linhas -- cada linha e' uma string_view
	auto linhas = split(dados, '\n');

	// Cabecalho
	auto cabecalho = split(linhas[0], ',');
	std::cout << "  Colunas: ";
	for (std::size_t i = 0; i < cabecalho.size(); ++i)
		std::cout << "\"" << cabecalho[i] << "\""
				<< (i+1 < cabecalho.size() ? ", " : "");
	std::cout << "\n\n";

	// Dados -- cada celula e' uma string_view sem copia
	double total_valores = 0.0;
	std::cout << "  " << std::left
			<< std::setw(5)  << "ID"
			<< std::setw(20) << "Nome"
			<< std::setw(20) << "Cidade"
			<< "Valor\n";
	std::cout << "  " << std::string(55, '-') << "\n";

	for (std::size_t i = 1; i < linhas.size(); ++i) {
		auto campos = split(linhas[i], ',');
		if (campos.size() < 4) continue;

		// std::stod nao aceita string_view diretamente -- convertemos
		// apenas o campo numerico (uma string de ~7 chars)
		double valor = std::stod(std::string(campos[3]));
		total_valores += valor;

		std::cout << "  " << std::setw(5)  << campos[0]
				<< std::setw(20) << campos[1]
				<< std::setw(20) << campos[2]
				<< std::fixed << std::setprecision(2) << valor << "\n";
	}
	std::cout << "  " << std::string(55, '-') << "\n";
	std::cout << "  " << std::setw(45) << "Total:" << total_valores << "\n\n";

	std::cout << "  Tokens criados: " << linhas.size()
			<< " linhas + campos internos\n";
	std::cout << "  Alocacoes extras: apenas " << (linhas.size() - 1)
			<< " (conversao de valor para double)\n\n";
}

// =====================================================================
//  DEMO 6 -- operacoes nativas de string_view
// =====================================================================
void demo_operacoes() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 6 -- Operacoes nativas de string_view\n";
	std::cout << "=====================================================\n\n";

	std::string_view sv = "Content-Type: application/json; charset=utf-8";
	std::cout << "  sv = \"" << sv << "\"\n\n";

	// find, substr -- tudo sem copia
	auto pos_colon = sv.find(':');
	std::cout << "  find(':')       = " << pos_colon << "\n";
	std::cout << "  substr(0, pos)  = \"" << sv.substr(0, pos_colon) << "\"\n";
	std::cout << "  substr(pos+2)   = \"" << sv.substr(pos_colon + 2) << "\"\n\n";

	// starts_with / ends_with (manual em C++17)
	std::cout << "  starts_with(\"Content\") = "
			<< std::boolalpha << starts_with(sv, "Content") << "\n";
	std::cout << "  ends_with(\"utf-8\")     = "
			<< ends_with(sv, "utf-8") << "\n\n";

	// remove_prefix / remove_suffix: avanca/recua o ponteiro
	std::string_view sv2 = sv;
	sv2.remove_prefix(pos_colon + 2);   // pula "Content-Type: "
	std::cout << "  remove_prefix(14) -> \"" << sv2 << "\"\n";

	// Encontra o tipo MIME antes do ';'
	auto pos_semi = sv2.find(';');
	std::string_view mime = sv2.substr(0, pos_semi);
	std::cout << "  MIME type: \"" << mime << "\"\n\n";

	// Comparacao lexicografica -- sem alocar
	std::string_view a = "alpha";
	std::string_view b = "beta";
	std::cout << "  \"alpha\" < \"beta\" : " << (a < b) << "\n";
	std::cout << "  \"alpha\" == \"alpha\": " << (a == "alpha") << "\n\n";

	// Uso em switch impossivel diretamente, mas facil com map ou if-chain
	std::cout << "  sizeof(string_view)  = " << sizeof(sv)
			<< " bytes\n";
	std::cout << "  sizeof(std::string)  = " << sizeof(std::string{})
			<< " bytes\n";
	std::cout << "  Ratio de tamanho     = "
			<< std::setprecision(1)
			<< (double)sizeof(std::string{}) / sizeof(sv) << "x menor\n\n";
}

int main() {
	demo_anatomia();
	demo_tokenizador();
	demo_lifetime();
	demo_benchmark();
	demo_parser_csv();
	demo_operacoes();
	return 0;
}