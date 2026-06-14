/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   array.cpp                                         :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:26:12 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:27:09 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <array>
#include <chrono>
#include <iomanip>
#include <numeric>   // std::iota
#include <vector>    // usado APENAS na comparação com heap

// ─── Tipo alias para a matriz 3×3 ────────────────────────────────────────────
// std::array<std::array<T, COLS>, ROWS>
// O tamanho é parte do TIPO — erro de dimensão é detectado em compile time.
using Mat3 = std::array<std::array<double, 3>, 3>;

// ─── Impressão formatada ──────────────────────────────────────────────────────
void imprimir(const Mat3& m, const std::string& label) {
	std::cout << label << "\n";
	for (const auto& linha : m) {                // range-for funciona nativamente
		std::cout << "  │";
		for (double v : linha)
			std::cout << std::setw(8) << std::fixed << std::setprecision(2) << v;
		std::cout << "  │\n";
	}
	std::cout << "\n";
}

// ─── Multiplicação de matrizes — versão stack (std::array) ───────────────────
// Tudo vive na stack: A, B e o resultado.
// O compilador pode colocar tudo em registradores ou usar SIMD
// porque os tamanhos são conhecidos em tempo de compilação.
Mat3 multiplicar(const Mat3& A, const Mat3& B) {
	Mat3 R{};                                    // zero-initializado
	for (int i = 0; i < 3; ++i)
		for (int k = 0; k < 3; ++k)             // loop k antes de j = cache friendly
			for (int j = 0; j < 3; ++j)
				R[i][j] += A[i][k] * B[k][j];
	return R;                                    // NRVO: sem cópia extra
}

// ─── Versão heap para comparação (std::vector dinâmico) ──────────────────────
// Representa a mesma matriz 3×3, mas com alocação no heap.
using MatVec = std::vector<std::vector<double>>;

MatVec multiplicar_heap(const MatVec& A, const MatVec& B) {
	int n = static_cast<int>(A.size());
	MatVec R(n, std::vector<double>(n, 0.0));    // 1 alloc para R + 3 allocs para linhas
	for (int i = 0; i < n; ++i)
		for (int k = 0; k < n; ++k)
			for (int j = 0; j < n; ++j)
				R[i][j] += A[i][k] * B[k][j];
	return R;
}

// ─── Benchmark ───────────────────────────────────────────────────────────────
template<typename Fn>
double medir_ms(Fn&& fn, int repeticoes) {
	auto t0 = std::chrono::high_resolution_clock::now();
	for (int i = 0; i < repeticoes; ++i) fn();
	auto t1 = std::chrono::high_resolution_clock::now();
	return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

// ─── Demonstração de propriedades de tipo ────────────────────────────────────
void demo_tipo() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 1 — std::array: tamanho é parte do tipo\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	Mat3 identidade = {{
		{1, 0, 0},
		{0, 1, 0},
		{0, 0, 1}
	}};

	Mat3 escala = {{
		{2, 0, 0},
		{0, 3, 0},
		{0, 0, 4}
	}};

	// std::array não decai para ponteiro como C-arrays:
	//   double a[3][3] → double** em parâmetros  (perde informação de tamanho)
	//   Mat3            → Mat3 em parâmetros      (tamanho preservado no tipo)
	std::cout << "sizeof(Mat3)  = " << sizeof(Mat3) << " bytes"
			<< "  (3 × 3 × " << sizeof(double) << " = " << 3*3*sizeof(double) << ")\n";
	std::cout << "sizeof(double**) = " << sizeof(double**) << " bytes  ← C-array decai para isso\n\n";

	imprimir(identidade, "Identidade:");
	imprimir(escala,     "Escala:");

	Mat3 resultado = multiplicar(identidade, escala);
	imprimir(resultado, "Identidade × Escala (deve ser igual à Escala):");

	// Verifica corretude
	bool ok = (resultado == escala);            // operator== nativo do std::array!
	std::cout << "Verificação operator==: " << (ok ? "✓ correto" : "✗ erro") << "\n\n";
}

// ─── Demonstração de inicialização e iteração ────────────────────────────────
void demo_inicializacao() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 2 — Inicialização e iteração\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	// fill(): preenche todos os elementos com um valor
	Mat3 zeros;
	for (auto& linha : zeros) linha.fill(0.0);

	// Acesso pelo índice flat com ponteiro (layout contíguo garantido)
	// Os bytes estão na stack, contíguos — mesmo layout de um double[9]
	double* ptr = zeros[0].data();
	for (int i = 0; i < 9; ++i)
		ptr[i] = static_cast<double>(i + 1);   // 1..9

	imprimir(zeros, "Preenchida via ponteiro flat (layout contíguo):");

	// Structured bindings em linhas (C++17)
	std::cout << "Diagonal principal via structured binding:\n";
	for (int i = 0; i < 3; ++i) {
		auto& [a, b, c] = zeros[i];             // desestrutura a linha i
		double diag = (i == 0 ? a : (i == 1 ? b : c));
		std::cout << "  [" << i << "][" << i << "] = " << diag << "\n";
	}
	std::cout << "\n";
}

// ─── Benchmark stack vs heap ─────────────────────────────────────────────────
void demo_benchmark() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 3 — Benchmark: stack (std::array) vs heap (std::vector)\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	const int N = 2'000'000;    // 2 milhões de multiplicações

	// Matrizes na stack
	Mat3 A = {{ {1,2,3},{4,5,6},{7,8,9} }};
	Mat3 B = {{ {9,8,7},{6,5,4},{3,2,1} }};
	volatile double sink_stack = 0;     // impede o compilador de otimizar o loop inteiro

	double t_stack = medir_ms([&] {
		Mat3 r = multiplicar(A, B);
		sink_stack += r[0][0];          // usa o resultado para forçar execução
	}, N);

	// Matrizes equivalentes no heap
	MatVec Av = {{1,2,3},{4,5,6},{7,8,9}};
	MatVec Bv = {{9,8,7},{6,5,4},{3,2,1}};
	volatile double sink_heap = 0;

	double t_heap = medir_ms([&] {
		MatVec r = multiplicar_heap(Av, Bv);
		sink_heap += r[0][0];
	}, N);

	// Resultados
	std::cout << std::fixed << std::setprecision(1);
	std::cout << "  " << N/1'000'000 << "M multiplicações 3×3:\n\n";
	std::cout << "  std::array  (stack) : " << std::setw(8) << t_stack << " ms\n";
	std::cout << "  std::vector (heap)  : " << std::setw(8) << t_heap  << " ms\n";
	std::cout << "  Speedup             : " << std::setw(8) << std::setprecision(2)
			<< t_heap / t_stack << "×\n\n";

	std::cout << "Por que stack é mais rápido?\n"
			<< "  • Zero malloc/free: array vive nos registradores ou cache L1\n"
			<< "  • Tamanho fixo: compilador vetoriza (SIMD) loops conhecidos\n"
			<< "  • Sem indireção: vector<vector> tem 2 níveis de ponteiro\n"
			<< "  • heap: 4 alocações por chamada (R + 3 linhas) = pressão no allocator\n\n";
}

int main() {
	demo_tipo();
	demo_inicializacao();
	demo_benchmark();
	return 0;
}