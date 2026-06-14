/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   sharedptr.cpp                                     :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:31:49 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:32:15 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <functional>

// =====================================================================
//  PARTE 1 -- Por que weak_ptr para o pai?
//
//  Se pai e filho usassem shared_ptr mutuamente:
//    pai->filhos contém shared_ptr<filho>   -- pai possui filho
//    filho->pai contém shared_ptr<pai>      -- filho possui pai
//
//  O ref-count nunca chega a zero. Nenhum é destruído. Memory leak.
//
//  Solução: weak_ptr não incrementa o ref-count.
//    pai->filhos contém shared_ptr<filho>   -- pai POSSUI filho
//    filho->pai contém weak_ptr<pai>        -- filho OBSERVA pai
//
//  Quando o pai é destruído, o ref-count dos filhos chega a zero
//  em cascata. O weak_ptr do filho simplesmente expira -- sem dangling.
// =====================================================================

enum class TipoNodo { Diretorio, Arquivo };

// Forward declaration necessaria porque Nodo referencia a si mesmo
struct Nodo;
using NodoPtr     = std::shared_ptr<Nodo>;
using NodoPtrFraco= std::weak_ptr<Nodo>;

struct Nodo {
	std::string   nome;
	TipoNodo      tipo;
	std::size_t   tamanho_bytes = 0;   // 0 para diretorios
	std::string   permissoes    = "rw-r--r--";

	// Ownership: pai POSSUI filhos -- shared_ptr
	std::vector<NodoPtr> filhos;

	// Observacao: filho nao POSSUI pai -- weak_ptr
	NodoPtrFraco pai;

	// Contador global para rastrear construcoes/destruicoes
	static inline int instancias_vivas = 0;

	explicit Nodo(std::string n, TipoNodo t, std::size_t sz = 0)
		: nome(std::move(n)), tipo(t), tamanho_bytes(sz)
	{
		++instancias_vivas;
		std::cout << "  [+] Nodo criado:   \"" << nome << "\""
				<< "  (vivos=" << instancias_vivas << ")\n";
	}

	~Nodo() {
		--instancias_vivas;
		std::cout << "  [-] Nodo destruido: \"" << nome << "\""
				<< "  (vivos=" << instancias_vivas << ")\n";
	}

	// Nao copiavel -- shared_ptr gerencia o lifetime
	Nodo(const Nodo&)            = delete;
	Nodo& operator=(const Nodo&) = delete;
};

// =====================================================================
//  PARTE 2 -- Arvore de diretórios
// =====================================================================

class ArvoreDir {
	NodoPtr raiz_;

	// Cria um nodo e já registra o pai via weak_ptr
	static NodoPtr criar_nodo(const std::string& nome,
							TipoNodo tipo,
							std::size_t sz = 0)
	{
		// make_shared: aloca o Nodo e o bloco de controle em uma unica alocacao
		// (mais cache-friendly que shared_ptr<T>(new T))
		return std::make_shared<Nodo>(nome, tipo, sz);
	}

public:
	explicit ArvoreDir(const std::string& nome_raiz) {
		raiz_ = criar_nodo(nome_raiz, TipoNodo::Diretorio);
	}

	// Adiciona filho a um diretorio pai
	// Retorna o filho para encadeamento
	NodoPtr adicionar(NodoPtr pai, const std::string& nome,
					TipoNodo tipo, std::size_t sz = 0)
	{
		if (pai->tipo != TipoNodo::Diretorio) {
			std::cerr << "  ERRO: nao e' possivel adicionar filho a um arquivo\n";
			return nullptr;
		}
		auto filho = criar_nodo(nome, tipo, sz);
		filho->pai = pai;            // weak_ptr: nao incrementa ref-count do pai
		pai->filhos.push_back(filho);// shared_ptr: filho agora tem ref-count 1 + N refs
		return filho;
	}

	// Remove um filho do pai (demonstra cancelamento de ref-count)
	bool remover(NodoPtr pai, const std::string& nome) {
		auto& filhos = pai->filhos;
		auto it = std::find_if(filhos.begin(), filhos.end(),
			[&nome](const NodoPtr& f){ return f->nome == nome; });
		if (it == filhos.end()) return false;

		std::cout << "\n  Removendo \"" << nome << "\" do pai \""
				<< pai->nome << "\":\n";
		filhos.erase(it);   // shared_ptr destruido -> ref-count do filho cai
		return true;        // se ref-count == 0, Nodo e filhos sao destruidos
	}

	NodoPtr raiz() const { return raiz_; }

	// Calcula tamanho total recursivo
	static std::size_t tamanho_total(const NodoPtr& n) {
		if (n->tipo == TipoNodo::Arquivo) return n->tamanho_bytes;
		std::size_t total = 0;
		for (const auto& f : n->filhos)
			total += tamanho_total(f);
		return total;
	}

	// Imprime a arvore com indentacao
	static void imprimir(const NodoPtr& n, int nivel = 0, bool ultimo = true) {
		std::string prefixo(nivel * 3, ' ');
		std::string conector = nivel == 0 ? "" : (ultimo ? "└─ " : "├─ ");
		std::string icone    = n->tipo == TipoNodo::Diretorio ? "[D]" : "[F]";

		// Usa weak_ptr para mostrar o pai sem prolongar seu lifetime
		std::string nome_pai = "(raiz)";
		if (auto p = n->pai.lock()) {   // lock(): tenta obter shared_ptr do weak
			nome_pai = p->nome;
		}

		// Ref-count: use_count() inclui o shared_ptr temporario de lock()
		// o valor real e' use_count() - 1 (subtrai o temporario desta funcao)
		long refs = n.use_count() - 1;  // -1 pelo parametro 'n' desta funcao

		std::cout << "  " << prefixo << conector << icone << " "
				<< std::left << std::setw(20) << n->nome
				<< " refs=" << refs;
		if (n->tipo == TipoNodo::Arquivo)
			std::cout << "  " << std::setw(6) << n->tamanho_bytes << "B";
		std::cout << "  pai=\"" << nome_pai << "\"\n";

		for (std::size_t i = 0; i < n->filhos.size(); ++i)
			imprimir(n->filhos[i], nivel + 1, i == n->filhos.size() - 1);
	}

	// Busca por nome em toda a arvore -- retorna weak_ptr (nao prolonga lifetime)
	static NodoPtrFraco buscar(const NodoPtr& raiz, const std::string& nome) {
		if (raiz->nome == nome) return raiz;
		for (const auto& f : raiz->filhos) {
			auto r = buscar(f, nome);
			if (!r.expired()) return r;
		}
		return {};   // weak_ptr vazio
	}
};

// =====================================================================
//  DEMO 1 -- ciclo de vida e ref-count em tempo real
// =====================================================================
void demo_ciclo_vida() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 1 -- Ciclo de vida e ref-count passo a passo\n";
	std::cout << "=====================================================\n\n";

	std::cout << "  Criando raiz:\n";
	auto raiz = std::make_shared<Nodo>("raiz", TipoNodo::Diretorio);
	std::cout << "  raiz.use_count() = " << raiz.use_count() << "  (so raiz aponta)\n\n";

	std::cout << "  Criando filho1 e adicionando a raiz:\n";
	auto filho1 = std::make_shared<Nodo>("filho1", TipoNodo::Arquivo, 1024);
	filho1->pai = raiz;            // weak_ptr: nao muda use_count da raiz
	raiz->filhos.push_back(filho1);// +1 em filho1 (raiz->filhos[0] aponta)

	std::cout << "  raiz.use_count()   = " << raiz.use_count()
			<< "  (so 'raiz' aponta -- weak_ptr do filho nao conta)\n";
	std::cout << "  filho1.use_count() = " << filho1.use_count()
			<< "  ('filho1' local + raiz->filhos[0])\n\n";

	std::cout << "  Criando ref extra para filho1:\n";
	{
		NodoPtr ref_extra = filho1;
		std::cout << "  filho1.use_count() dentro do bloco = "
				<< filho1.use_count() << "\n";
	}   // ref_extra destruida aqui
	std::cout << "  filho1.use_count() apos bloco = "
			<< filho1.use_count() << "  (ref_extra destruida)\n\n";

	std::cout << "  Soltando 'filho1' local:\n";
	filho1.reset();   // solta a referencia local
	std::cout << "  filho1 local resetado. Nodo ainda vivo? "
			<< (raiz->filhos[0] ? "sim" : "nao")
			<< "  (raiz->filhos[0] ainda aponta)\n\n";

	std::cout << "  Soltando raiz (destroi a arvore inteira):\n";
	raiz.reset();
	std::cout << "  Nodo::instancias_vivas = " << Nodo::instancias_vivas
			<< "  (deve ser 0)\n\n";
}

// =====================================================================
//  DEMO 2 -- arvore completa com delecao em cascata
// =====================================================================
void demo_arvore_cascata() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 2 -- Arvore de diretórios e delecao em cascata\n";
	std::cout << "=====================================================\n\n";

	std::cout << "  Construindo arvore:\n";
	ArvoreDir fs("/");

	auto home    = fs.adicionar(fs.raiz(), "home",    TipoNodo::Diretorio);
	auto carlos  = fs.adicionar(home,      "carlos",  TipoNodo::Diretorio);
	auto docs    = fs.adicionar(carlos,    "docs",    TipoNodo::Diretorio);
	auto projetos= fs.adicionar(carlos,    "projetos",TipoNodo::Diretorio);

	fs.adicionar(docs,    "relatorio.pdf", TipoNodo::Arquivo, 204800);
	fs.adicionar(docs,    "notas.txt",     TipoNodo::Arquivo,   1024);
	fs.adicionar(projetos,"main.cpp",      TipoNodo::Arquivo,   8192);
	fs.adicionar(projetos,"CMakeLists.txt",TipoNodo::Arquivo,    512);

	auto etc     = fs.adicionar(fs.raiz(), "etc",     TipoNodo::Diretorio);
	fs.adicionar(etc, "hosts",             TipoNodo::Arquivo,   1536);
	fs.adicionar(etc, "passwd",            TipoNodo::Arquivo,   2048);

	auto var     = fs.adicionar(fs.raiz(), "var",     TipoNodo::Diretorio);
	auto log     = fs.adicionar(var,       "log",     TipoNodo::Diretorio);
	fs.adicionar(log, "syslog",            TipoNodo::Arquivo, 1048576);
	fs.adicionar(log, "auth.log",          TipoNodo::Arquivo,  102400);

	std::cout << "\n  Arvore construida. Estrutura atual:\n";
	ArvoreDir::imprimir(fs.raiz());
	std::cout << "\n  Tamanho total: "
			<< ArvoreDir::tamanho_total(fs.raiz()) << " bytes"
			<< "  | Nodos vivos: " << Nodo::instancias_vivas << "\n";

	// ── Delecao parcial: remove "carlos" inteiro ─────────────────────
	// Quando home->filhos[0] (shared_ptr para carlos) e' destruido:
	//   carlos: refs 2->1->0  -> destruido
	//   docs:   refs 1->0     -> destruido (filho de carlos)
	//   projetos: refs 1->0   -> destruido
	//   relatorio.pdf, notas.txt, main.cpp, CMakeLists.txt: todos 0 -> destruidos
	fs.remover(home, "carlos");
	std::cout << "  Nodos vivos apos remover carlos: " << Nodo::instancias_vivas << "\n";

	std::cout << "\n  Arvore apos remocao:\n";
	ArvoreDir::imprimir(fs.raiz());
	std::cout << "\n  Tamanho total: "
			<< ArvoreDir::tamanho_total(fs.raiz()) << " bytes\n\n";

	// Quando 'fs' sai de escopo, raiz_ e destruido -> cascata total
	std::cout << "  fs saindo de escopo -- cascata final:\n";
}

// =====================================================================
//  DEMO 3 -- weak_ptr: observacao sem ownership
// =====================================================================
void demo_weak_ptr() {
	std::cout << "\n=====================================================\n";
	std::cout << " DEMO 3 -- weak_ptr: observar sem prolongar lifetime\n";
	std::cout << "=====================================================\n\n";

	NodoPtrFraco observador;

	{
		std::cout << "  Criando nodo dentro de bloco:\n";
		auto nodo = std::make_shared<Nodo>("temporario", TipoNodo::Arquivo, 512);
		observador = nodo;   // weak_ptr nao incrementa ref-count

		std::cout << "  nodo.use_count()     = " << nodo.use_count()
				<< "  (weak_ptr nao conta)\n";
		std::cout << "  observador.expired() = "
				<< std::boolalpha << observador.expired() << "\n";

		// lock() retorna shared_ptr valido se o nodo ainda existe
		if (auto ptr = observador.lock()) {
			std::cout << "  lock() bem-sucedido: \"" << ptr->nome << "\""
					<< "  use_count dentro do lock = " << ptr.use_count() << "\n";
		}
		std::cout << "\n  Bloco saindo de escopo...\n";
	}   // nodo destruido aqui -- weak_ptr expira automaticamente

	std::cout << "\n  Apos escopo:\n";
	std::cout << "  observador.expired() = " << observador.expired()
			<< "  (nodo foi destruido)\n";
	std::cout << "  lock() retorna: "
			<< (observador.lock() ? "shared_ptr valido" : "nullptr (expirado)")
			<< "\n\n";

	// Demonstra o bug classico que weak_ptr evita:
	// Se usassemos shared_ptr para o pai E o filho:
	std::cout << "  BUG de ciclo com shared_ptr mutuo (simulado):\n";
	{
		struct NodoCiclico {
			std::string nome;
			std::shared_ptr<NodoCiclico> proximo;  // BUG: deveria ser weak_ptr
			~NodoCiclico() {
				std::cout << "    destruindo " << nome << "\n";
			}
		};

		auto a = std::make_shared<NodoCiclico>(); a->nome = "A";
		auto b = std::make_shared<NodoCiclico>(); b->nome = "B";
		a->proximo = b;
		b->proximo = a;  // ciclo: a aponta para b, b aponta para a
		// Quando a e b saem de escopo, use_count nunca chega a 0
		// Nenhum destrutor e' chamado -> MEMORY LEAK
		std::cout << "    a.use_count() = " << a.use_count()
				<< "  b.use_count() = " << b.use_count() << "\n";
		std::cout << "    Saindo do escopo -- os destrutores NAO serao chamados:\n";
	}
	std::cout << "    (nenhuma mensagem de destruicao acima = memory leak!)\n\n";
}

// =====================================================================
//  DEMO 4 -- busca com weak_ptr e make_shared vs new
// =====================================================================
void demo_busca_e_custos() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 4 -- Busca via weak_ptr e make_shared vs new\n";
	std::cout << "=====================================================\n\n";

	ArvoreDir fs("sistema");
	auto bin  = fs.adicionar(fs.raiz(), "bin",  TipoNodo::Diretorio);
	auto lib  = fs.adicionar(fs.raiz(), "lib",  TipoNodo::Diretorio);
			fs.adicionar(bin, "bash",  TipoNodo::Arquivo, 1200000);
			fs.adicionar(bin, "ls",    TipoNodo::Arquivo,  140000);
	auto libc = fs.adicionar(lib, "libc.so",  TipoNodo::Arquivo, 2000000);
			fs.adicionar(lib, "libm.so",  TipoNodo::Arquivo,  500000);

	// Busca retorna weak_ptr -- nao prolonga o lifetime do resultado
	std::cout << "  Buscando \"bash\" na arvore:\n";
	auto ref = ArvoreDir::buscar(fs.raiz(), "bash");

	if (auto ptr = ref.lock()) {
		std::cout << "  Encontrado: \"" << ptr->nome << "\""
				<< "  tamanho=" << ptr->tamanho_bytes << "B\n";
		// Navega para o pai via weak_ptr do proprio nodo
		if (auto p = ptr->pai.lock())
			std::cout << "  Pai: \"" << p->nome << "\"\n";
		if (auto p = ptr->pai.lock()) {
			if (auto gp = p->pai.lock())
				std::cout << "  Avo: \"" << gp->nome << "\"\n";
		}
	}

	std::cout << "\n  Buscando \"inexistente\":\n";
	auto nao_existe = ArvoreDir::buscar(fs.raiz(), "inexistente");
	std::cout << "  expired() = " << nao_existe.expired() << "\n\n";

	// make_shared vs shared_ptr(new T): diferenca de alocacoes
	std::cout << "  make_shared vs shared_ptr(new Nodo):\n\n";
	std::cout << "    make_shared<Nodo>(...):\n";
	std::cout << "      -> 1 alocacao: [Nodo | bloco_controle] contiguos\n";
	std::cout << "      -> melhor cache locality, menos fragmentacao\n\n";
	std::cout << "    shared_ptr<Nodo>(new Nodo(...)):\n";
	std::cout << "      -> 2 alocacoes: new Nodo + new bloco_controle separados\n";
	std::cout << "      -> exception unsafe: se bloco_controle falhar, leak\n\n";

	// Prova numerica: sizeof do bloco de controle
	auto ptr_make  = std::make_shared<Nodo>("make",  TipoNodo::Arquivo);
	auto ptr_new   = std::shared_ptr<Nodo>(new Nodo("new_t", TipoNodo::Arquivo));

	std::cout << "    sizeof(shared_ptr<Nodo>) = " << sizeof(ptr_make)
			<< " bytes  (ponteiro para T + ponteiro para bloco_controle)\n";
	std::cout << "    ptr_make.use_count()  = " << ptr_make.use_count() << "\n";
	std::cout << "    ptr_new.use_count()   = " << ptr_new.use_count()  << "\n\n";

	std::cout << "  Saindo de demo -- destruicoes em cascata:\n";
}

int main() {
	demo_ciclo_vida();
	demo_arvore_cascata();
	demo_weak_ptr();
	demo_busca_e_custos();

	std::cout << "\n  Nodo::instancias_vivas ao final = "
			<< Nodo::instancias_vivas << "  (deve ser 0 -- zero leaks)\n";
	return 0;
}