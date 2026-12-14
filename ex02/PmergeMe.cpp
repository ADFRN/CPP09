#include "PmergeMe.hpp"
#include <cstdlib>
#include <climits>
#include <cerrno>
#include <iomanip>
#include <stdexcept>
#include <algorithm>
#include <sys/time.h>

PmergeMe::PmergeMe() {}

PmergeMe::PmergeMe(const PmergeMe &other) : _vec(other._vec), _deq(other._deq) {}

PmergeMe &PmergeMe::operator=(const PmergeMe &other)
{
	if (this != &other)
	{
		_vec = other._vec;
		_deq = other._deq;
	}
	return *this;
}

PmergeMe::~PmergeMe() {}

// Accepte uniquement des chiffres (un '+' initial est toléré), valeur dans [0, INT_MAX].
bool PmergeMe::isValidNumber(const std::string &str)
{
	size_t i = 0;

	if (str.empty())
		return false;
	if (str[0] == '+')
		i++;
	if (i == str.size())
		return false;
	for (; i < str.size(); i++)
		if (str[i] < '0' || str[i] > '9')
			return false;
	errno = 0;
	long val = std::strtol(str.c_str(), NULL, 10);
	if (errno == ERANGE || val > INT_MAX)
		return false;
	return true;
}

int PmergeMe::toInt(const std::string &str)
{
	return static_cast<int>(std::strtol(str.c_str(), NULL, 10));
}

void PmergeMe::checkArgs(int argc, char **argv)
{
	if (argc < 2)
		throw std::runtime_error("Error");
	for (int i = 1; i < argc; i++)
		if (!isValidNumber(argv[i]))
			throw std::runtime_error("Error");
}

double PmergeMe::getTimeMicro()
{
	struct timeval tv;

	gettimeofday(&tv, NULL);
	return static_cast<double>(tv.tv_sec) * 1000000.0 + static_cast<double>(tv.tv_usec);
}

void PmergeMe::run(int argc, char **argv)
{
	checkArgs(argc, argv);

	std::cout << "Before:";
	for (int i = 1; i < argc; i++)
		std::cout << " " << toInt(argv[i]);
	std::cout << std::endl;

	// vector
	double start = getTimeMicro();
	_vec.clear();
	for (int i = 1; i < argc; i++)
		_vec.push_back(toInt(argv[i]));
	sortVector(_vec);
	double timeVec = getTimeMicro() - start;

	// deque
	start = getTimeMicro();
	_deq.clear();
	for (int i = 1; i < argc; i++)
		_deq.push_back(toInt(argv[i]));
	sortDeque(_deq);
	double timeDeq = getTimeMicro() - start;

	printSequence("After:", _vec);

	std::cout << std::fixed << std::setprecision(5);
	std::cout << "Time to process a range of " << _vec.size()
			  << " elements with std::vector : " << timeVec << " us" << std::endl;
	std::cout << "Time to process a range of " << _deq.size()
			  << " elements with std::deque  : " << timeDeq << " us" << std::endl;
}

// J(0)=0, J(1)=1, J(n)=J(n-1)+2*J(n-2) -> 0 1 1 3 5 11 21 43 ...
size_t PmergeMe::jacobsthal(size_t n)
{
	if (n == 0)
		return 0;
	if (n == 1)
		return 1;
	size_t prev2 = 0, prev1 = 1, curr = 1;
	for (size_t i = 2; i <= n; i++)
	{
		curr = prev1 + 2 * prev2;
		prev2 = prev1;
		prev1 = curr;
	}
	return curr;
}

// Indices (1-based) des b à insérer, b1 exclu :
// 3 2 | 5 4 | 11 10 9 8 7 6 | 21 ... 12 | ...  (bornés par nbPairs)
std::vector<size_t> PmergeMe::buildInsertionOrder(size_t nbPairs)
{
	std::vector<size_t> order;
	size_t n = 3;
	size_t prev = jacobsthal(n - 1);

	while (prev < nbPairs)
	{
		size_t curr = jacobsthal(n);
		size_t top = std::min(curr, nbPairs);
		for (size_t k = top; k > prev; k--)
			order.push_back(k);
		prev = curr;
		n++;
	}
	return order;
}

void PmergeMe::sortVector(std::vector<int> &seq)
{
	if (seq.size() < 2)
		return;

	std::vector<std::pair<int, int> > pairs;
	bool hasStraggler;
	int straggler;
	makePairsVector(seq, pairs, hasStraggler, straggler);
	sortPairsByWinnerVector(pairs);
	std::vector<int> mainChain;
	mainChain.push_back(pairs[0].second);
	for (size_t i = 0; i < pairs.size(); i++)
		mainChain.push_back(pairs[i].first);

	insertPendVector(mainChain, pairs);

	if (hasStraggler)
		binaryInsertVector(mainChain, straggler, mainChain.size());

	seq = mainChain;
}

void PmergeMe::makePairsVector(const std::vector<int> &seq,
		std::vector<std::pair<int, int> > &pairs, bool &hasStraggler, int &straggler)
{
	pairs.clear();
	for (size_t i = 0; i + 1 < seq.size(); i += 2)
	{
		if (seq[i] > seq[i + 1])
			pairs.push_back(std::make_pair(seq[i], seq[i + 1]));
		else
			pairs.push_back(std::make_pair(seq[i + 1], seq[i]));
	}
	hasStraggler = (seq.size() % 2 == 1);
	straggler = hasStraggler ? seq[seq.size() - 1] : 0;
}

// Trie les "a" en rappelant sortVector (récursion), puis remet les paires
// dans cet ordre. Le tableau "used" gère les doublons.
void PmergeMe::sortPairsByWinnerVector(std::vector<std::pair<int, int> > &pairs)
{
	std::vector<int> winners;
	for (size_t i = 0; i < pairs.size(); i++)
		winners.push_back(pairs[i].first);

	sortVector(winners);

	std::vector<std::pair<int, int> > sorted;
	std::vector<bool> used(pairs.size(), false);
	for (size_t i = 0; i < winners.size(); i++)
	{
		for (size_t j = 0; j < pairs.size(); j++)
		{
			if (!used[j] && pairs[j].first == winners[i])
			{
				sorted.push_back(pairs[j]);
				used[j] = true;
				break;
			}
		}
	}
	pairs = sorted;
}

// mainChain = b1 a1 a2 ... an. posA[k] = position actuelle de a(k+1).
// Chaque bk est cherché uniquement dans [0, position de ak[.
void PmergeMe::insertPendVector(std::vector<int> &mainChain,
		const std::vector<std::pair<int, int> > &pairs)
{
	std::vector<size_t> posA(pairs.size());
	for (size_t i = 0; i < pairs.size(); i++)
		posA[i] = i + 1;

	std::vector<size_t> order = buildInsertionOrder(pairs.size());
	for (size_t i = 0; i < order.size(); i++)
	{
		size_t k = order[i] - 1;
		size_t inserted = binaryInsertVector(mainChain, pairs[k].second, posA[k]);
		for (size_t j = 0; j < posA.size(); j++)
			if (posA[j] >= inserted)
				posA[j]++;
	}
}

// Insère value dans chain[0, end[ par recherche binaire, renvoie sa position.
size_t PmergeMe::binaryInsertVector(std::vector<int> &chain, int value, size_t end)
{
	size_t low = 0;
	size_t high = end;

	while (low < high)
	{
		size_t mid = low + (high - low) / 2;
		if (value < chain[mid])
			high = mid;
		else
			low = mid + 1;
	}
	chain.insert(chain.begin() + low, value);
	return low;
}

void PmergeMe::sortDeque(std::deque<int> &seq)
{
	if (seq.size() < 2)
		return;

	std::deque<std::pair<int, int> > pairs;
	bool hasStraggler;
	int straggler;
	makePairsDeque(seq, pairs, hasStraggler, straggler);

	sortPairsByWinnerDeque(pairs);

	std::deque<int> mainChain;
	for (size_t i = 0; i < pairs.size(); i++)
		mainChain.push_back(pairs[i].first);
	mainChain.push_front(pairs[0].second);

	insertPendDeque(mainChain, pairs);

	if (hasStraggler)
		binaryInsertDeque(mainChain, straggler, mainChain.size());

	seq = mainChain;
}

void PmergeMe::makePairsDeque(const std::deque<int> &seq,
		std::deque<std::pair<int, int> > &pairs, bool &hasStraggler, int &straggler)
{
	pairs.clear();
	for (size_t i = 0; i + 1 < seq.size(); i += 2)
	{
		if (seq[i] > seq[i + 1])
			pairs.push_back(std::make_pair(seq[i], seq[i + 1]));
		else
			pairs.push_back(std::make_pair(seq[i + 1], seq[i]));
	}
	hasStraggler = (seq.size() % 2 == 1);
	straggler = hasStraggler ? seq[seq.size() - 1] : 0;
}

void PmergeMe::sortPairsByWinnerDeque(std::deque<std::pair<int, int> > &pairs)
{
	std::deque<int> winners;
	for (size_t i = 0; i < pairs.size(); i++)
		winners.push_back(pairs[i].first);

	sortDeque(winners);

	std::deque<std::pair<int, int> > sorted;
	std::deque<bool> used(pairs.size(), false);
	for (size_t i = 0; i < winners.size(); i++)
	{
		for (size_t j = 0; j < pairs.size(); j++)
		{
			if (!used[j] && pairs[j].first == winners[i])
			{
				sorted.push_back(pairs[j]);
				used[j] = true;
				break;
			}
		}
	}
	pairs = sorted;
}

void PmergeMe::insertPendDeque(std::deque<int> &mainChain,
		const std::deque<std::pair<int, int> > &pairs)
{
	std::deque<size_t> posA(pairs.size());
	for (size_t i = 0; i < pairs.size(); i++)
		posA[i] = i + 1;

	std::vector<size_t> order = buildInsertionOrder(pairs.size());
	for (size_t i = 0; i < order.size(); i++)
	{
		size_t k = order[i] - 1;
		size_t inserted = binaryInsertDeque(mainChain, pairs[k].second, posA[k]);
		for (size_t j = 0; j < posA.size(); j++)
			if (posA[j] >= inserted)
				posA[j]++;
	}
}

size_t PmergeMe::binaryInsertDeque(std::deque<int> &chain, int value, size_t end)
{
	size_t low = 0;
	size_t high = end;

	while (low < high)
	{
		size_t mid = low + (high - low) / 2;
		if (value < chain[mid])
			high = mid;
		else
			low = mid + 1;
	}
	chain.insert(chain.begin() + low, value);
	return low;
}
