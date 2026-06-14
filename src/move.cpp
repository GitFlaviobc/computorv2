/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   move.cpp                                          :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:32:28 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:32:38 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>
#include <numeric>
#include <algorithm>
#include <cstring>
#include <sstream>

// =====================================================================
//  CONCEITO CENTRAL
//
//  std::move nao move nada. Ele e' um cast para rvalue reference (T&&).
//  O que realmente move e' o MOVE CONSTRUCTOR ou MOVE ASSIGNMENT do tipo.
//
//  Para std::vector:
//    Move constructor: troca os tres ponteiros internos (begin, end, cap)
//                      O(1) -- independente do numero de elementos
//    Copy constructor: aloca nova memoria, copia cada elemento
//                      O(n) -- proporcional ao numero de elementos
//
//  Para std::string:
//    String curta (SSO <= ~15 chars): move copia os bytes do buffer
//    String longa (> SSO):           move rouba o ponteiro heap -- O(1)
// =====================================================================

using Clock    = std::chrono::high_resolution_clock;
using Micros   = std::chrono::duration<double, std::micro>;
using Millis   = std::chrono::duration<double, std::milli>;

// Retorna endereco do buffer interno de um vector como string hex
template<typename T>
std::string endereco_buffer(const std::vector<T>& v) {
	if (v.empty()) return "(vazio)";
	std::ostringstream ss;
	ss << "0x" << std::hex << std::uppercase
	<< reinterpret_cast<std::uintptr_t>(v.data());
	return ss.str();
}

// Retorna endereco do buffer interno de uma string (se long string)
std::string endereco_str(const std::string& s) {
	std::ostringstream ss;
	ss << "0x" << std::hex << std::uppercase
	<< reinterpret_cast<std::uintptr_t>(s.data());
	return ss.str();
}

// Mede tempo de uma funcao em microsegundos, repete N vezes
template<typename Fn>
double medir_us(Fn&& fn, int repeticoes = 1) {
	auto t0 = Clock::now();
	for (int i = 0; i < repeticoes; ++i) fn();
	auto t1 = Clock::now();
	return Micros(t1 - t0).count() / repeticoes;
}

// =====================================================================
//  DEMO 1 -- std::move e o cast: o que realmente acontece
// =====================================================================
void demo_anatomia_move() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 1 -- Anatomia: std::move e' so um cast\n";
	std::cout << "=====================================================\n\n";

	std::string s = "Hello, World! Este e' um texto longo o suficiente.";
	std::cout << "  s original:\n";
	std::cout << "    valor    = \"" << s << "\"\n";
	std::cout << "    tamanho  = " << s.size() << " chars\n";
	std::cout << "    &s.data()= " << endereco_str(s) << "  (buffer heap)\n\n";

	// std::move(s) retorna string&& -- apenas um cast, s ainda existe
	// O move constructor de string e' chamado ao construir 's2'
	std::string s2 = std::move(s);

	std::cout << "  Apos: string s2 = std::move(s):\n";
	std::cout << "    s2.data()  = " << endereco_str(s2)
			<< "  (MESMO endereco de antes!)\n";
	std::cout << "    s  agora   = \"" << s  << "\""
			<< "  (estado valido mas nao especificado)\n";
	std::cout << "    s.empty()  = " << std::boolalpha << s.empty() << "\n\n";

	std::cout << "  O que aconteceu internamente:\n";
	std::cout << "    s2.data = s.data  (roubo do ponteiro)\n";
	std::cout << "    s.data  = nullptr (ou string vazia -- impl. dependente)\n";
	std::cout << "    Zero bytes copiados. O(1) independente do tamanho.\n\n";

	// SSO: strings curtas nao usam heap -- move COPIA os bytes do buffer
	std::string curta  = "abc";  // SSO: buffer interno da string
	std::string curta2 = std::move(curta);
	std::cout << "  SSO (Small String Optimization):\n";
	std::cout << "    String curta (<=15 chars): buffer DENTRO da string\n";
	std::cout << "    Move ainda copia os bytes, mas sao no maximo 15\n";
	std::cout << "    sizeof(std::string) = " << sizeof(std::string) << " bytes\n\n";
}

// =====================================================================
//  DEMO 2 -- vector: move troca tres ponteiros vs copy aloca + copia tudo
// =====================================================================
void demo_vector_interno() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 2 -- Internals do vector: move vs copy\n";
	std::cout << "=====================================================\n\n";

	std::vector<int> original(10, 42);
	std::cout << "  original:\n";
	std::cout << "    data()   = " << endereco_buffer(original) << "\n";
	std::cout << "    size     = " << original.size() << "\n";
	std::cout << "    capacity = " << original.capacity() << "\n\n";

	// -- COPIA ----------------------------------------------------
	std::vector<int> copiado = original;   // aloca novo buffer, copia 10 ints
	std::cout << "  copiado = original  (copy constructor):\n";
	std::cout << "    data() = " << endereco_buffer(copiado)
			<< "  (DIFERENTE -- nova alocacao)\n";
	std::cout << "    original ainda tem " << original.size()
			<< " elementos? " << (original.empty() ? "nao" : "sim") << "\n\n";

	// -- MOVE -----------------------------------------------------
	std::vector<int> movido = std::move(original);  // troca tres ponteiros
	std::cout << "  movido = std::move(original)  (move constructor):\n";
	std::cout << "    data() = " << endereco_buffer(movido)
			<< "  (MESMO endereco que 'original' tinha)\n";
	std::cout << "    original.size()     = " << original.size()
			<< "  (zerado -- ownership transferida)\n";
	std::cout << "    original.data()     = "
			<< (original.data() ? "nao-nulo" : "nullptr")
			<< "  (impl. dependente)\n\n";

	std::cout << "  O que o move constructor de vector faz:\n";
	std::cout << "    novo.begin_   = velho.begin_   // troca ponteiro\n";
	std::cout << "    novo.end_     = velho.end_     // troca ponteiro\n";
	std::cout << "    novo.cap_end_ = velho.cap_end_ // troca ponteiro\n";
	std::cout << "    velho.begin_  = nullptr        // esvazia original\n";
	std::cout << "    -> 3 atribuicoes de ponteiro. Zero bytes de dados.\n\n";
}

// =====================================================================
//  DEMO 3 -- benchmark principal: 1 milhao de strings
// =====================================================================
void demo_benchmark_principal() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 3 -- Benchmark: 1 milhao de strings\n";
	std::cout << "=====================================================\n\n";

	const int N = 1'000'000;

	// Fabrica o vector de strings longas (>SSO para forcar heap alloc por string)
	auto fabricar = [&]() -> std::vector<std::string> {
		std::vector<std::string> v;
		v.reserve(N);
		for (int i = 0; i < N; ++i)
			v.push_back("entrada_numero_" + std::to_string(i)
					+ "_dados_longos_para_evitar_SSO_xxxxxxxxxx");
		return v;
	};

	// -- COPY ------------------------------------------------------
	double t_copy;
	std::string addr_src_copy, addr_dst_copy;
	std::size_t sz_copy;
	{
		auto src = fabricar();
		addr_src_copy = endereco_buffer(src);

		std::vector<std::string> dst;
		t_copy = medir_us([&]{
			dst = src;   // copy assignment: aloca + copia N strings
		});

		addr_dst_copy = endereco_buffer(dst);
		sz_copy       = dst.size();
		// src ainda valido
	}

	// -- MOVE ------------------------------------------------------
	double t_move;
	std::string addr_src_before, addr_src_after, addr_dst_move;
	std::size_t sz_move, src_sz_after;
	{
		auto src = fabricar();
		addr_src_before = endereco_buffer(src);

		std::vector<std::string> dst;
		t_move = medir_us([&]{
			dst = std::move(src);   // move assignment: troca ponteiros
		});

		addr_dst_move  = endereco_buffer(dst);
		addr_src_after = endereco_buffer(src);
		sz_move        = dst.size();
		src_sz_after   = src.size();
	}

	// -- RESULTADOS ------------------------------------------------
	std::cout << "  " << N/1'000'000 << " milhao de strings ("
			<< "~50 chars cada, acima do SSO):\n\n";

	std::cout << "  [COPY]\n";
	std::cout << "    src.data()  = " << addr_src_copy << "\n";
	std::cout << "    dst.data()  = " << addr_dst_copy
			<< "  <- DIFERENTE (nova alocacao)\n";
	std::cout << "    dst.size()  = " << sz_copy << "\n";
	std::cout << "    tempo       = " << std::fixed << std::setprecision(1)
			<< t_copy / 1000.0 << " ms\n\n";

	std::cout << "  [MOVE]\n";
	std::cout << "    src.data() antes = " << addr_src_before << "\n";
	std::cout << "    dst.data()       = " << addr_dst_move
			<< "  <- MESMO (ponteiro transferido)\n";
	std::cout << "    src.data() depois= " << addr_src_after
			<< "  (src esvaziado)\n";
	std::cout << "    src.size() depois= " << src_sz_after << "\n";
	std::cout << "    dst.size()       = " << sz_move << "\n";
	std::cout << "    tempo            = " << t_move
			<< " us  (microsegundos!)\n\n";

	double speedup = t_copy / t_move;
	std::cout << "  Speedup: " << std::setprecision(0) << speedup << "x mais rapido\n";
	std::cout << "  Bytes copiados: copy=" << (sz_copy * 64) / 1024
			<< " KB aprox.  move=0 bytes\n\n";
}

// =====================================================================
//  DEMO 4 -- move em funcoes: retorno, parametros e emplace
// =====================================================================
void demo_move_em_funcoes() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 4 -- Move em funcoes: NRVO, sink e emplace\n";
	std::cout << "=====================================================\n\n";

	// ── NRVO (Named Return Value Optimization) ────────────────────
	// Compilador elide a copia/move -- constroi direto no destino
	auto criar_vetor = [](int n) -> std::vector<std::string> {
		std::vector<std::string> v;
		v.reserve(n);
		for (int i = 0; i < n; ++i)
			v.emplace_back("item_" + std::to_string(i));
		return v;   // NRVO: sem copia, sem move -- construcao direta
	};

	std::cout << "  NRVO -- Named Return Value Optimization:\n";
	auto v1 = criar_vetor(5);
	std::cout << "    auto v1 = criar_vetor(5);\n";
	std::cout << "    v1.data() = " << endereco_buffer(v1) << "\n";
	std::cout << "    (compilador constroi v diretamente em v1 -- zero copias)\n\n";

	// ── Sink parameter: funcao que consome o argumento ────────────
	// Padrao: receba por valor e use std::move internamente
	auto processar = [](std::vector<std::string> dados) -> std::size_t {
		// 'dados' e' propriedade desta funcao -- pode mover livremente
		std::sort(dados.begin(), dados.end());
		return dados.size();
	};

	std::cout << "  Sink parameter (funcao que toma ownership):\n";
	std::vector<std::string> fonte = {"banana", "abacaxi", "caju", "damasco"};
	std::string addr_antes = endereco_buffer(fonte);

	// Passa por move: nenhuma copia, 'fonte' fica vazio
	auto n = processar(std::move(fonte));

	std::cout << "    processar(std::move(fonte)):\n";
	std::cout << "    fonte.size() apos  = " << fonte.size()
			<< "  (ownership transferida)\n";
	std::cout << "    elementos processados = " << n << "\n\n";

	// ── emplace_back vs push_back ─────────────────────────────────
	std::cout << "  emplace_back vs push_back:\n\n";

	struct Ponto {
		double x, y, z;
		std::string nome;
		Ponto(double x, double y, double z, std::string n)
			: x(x), y(y), z(z), nome(std::move(n)) {}
	};

	std::vector<Ponto> pontos;
	pontos.reserve(3);

	// push_back com move: constroi fora, move para dentro
	Ponto p_temp(1.0, 2.0, 3.0, "origem");
	pontos.push_back(std::move(p_temp));   // move constructor chamado

	// emplace_back: constroi DIRETAMENTE no vector, sem intermediario
	pontos.emplace_back(4.0, 5.0, 6.0, "destino");
	pontos.emplace_back(7.0, 8.0, 9.0, "meio");

	std::cout << "    push_back(move(p)):  1 construcao + 1 move\n";
	std::cout << "    emplace_back(args):  1 construcao direta no vector\n";
	std::cout << "    Pontos inseridos: " << pontos.size() << "\n\n";
}

// =====================================================================
//  DEMO 5 -- move assignment vs swap: reorganizacao de colecoes
// =====================================================================
void demo_move_assignment() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 5 -- Move assignment e swap de colecoes\n";
	std::cout << "=====================================================\n\n";

	std::vector<std::string> a = {"alpha", "beta",  "gamma"};
	std::vector<std::string> b = {"delta", "epsilon"};

	std::string addr_a = endereco_buffer(a);
	std::string addr_b = endereco_buffer(b);

	std::cout << "  Antes:\n";
	std::cout << "    a.data() = " << addr_a
			<< "  size=" << a.size() << "\n";
	std::cout << "    b.data() = " << addr_b
			<< "  size=" << b.size() << "\n\n";

	// std::swap usa move internamente: 3 move-assignments, zero copias
	std::swap(a, b);

	std::cout << "  Apos std::swap(a, b):\n";
	std::cout << "    a.data() = " << endereco_buffer(a)
			<< "  size=" << a.size()
			<< "  <- era o buffer de b\n";
	std::cout << "    b.data() = " << endereco_buffer(b)
			<< "  size=" << b.size()
			<< "  <- era o buffer de a\n\n";

	std::cout << "  std::swap internamente:\n";
	std::cout << "    tmp = std::move(a)   // a esvazia, tmp recebe buffer de a\n";
	std::cout << "    a   = std::move(b)   // b esvazia, a recebe buffer de b\n";
	std::cout << "    b   = std::move(tmp) // b recebe buffer original de a\n";
	std::cout << "    -> 3 move-assignments, zero copias de dados\n\n";

	// Move assignment: b recebe ownership de um temporario anonimo
	std::cout << "  Move assignment de temporario:\n";
	b = std::vector<std::string>{"novo1", "novo2", "novo3", "novo4"};
	std::cout << "    b = vector{...}   // temporario criado e movido para b\n";
	std::cout << "    b.size() = " << b.size() << "\n";
	std::cout << "    b[0]     = " << b[0] << "\n\n";
}

int main() {
	demo_anatomia_move();
	demo_vector_interno();
	demo_benchmark_principal();
	demo_move_em_funcoes();
	demo_move_assignment();
	return 0;
}