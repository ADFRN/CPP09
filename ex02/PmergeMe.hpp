#ifndef PMERGEME_HPP
# define PMERGEME_HPP

# include <vector>
# include <deque>
# include <string>
# include <utility>
# include <iostream>

class PmergeMe
{
	public:
		PmergeMe();
		PmergeMe(const PmergeMe &other);
		PmergeMe &operator=(const PmergeMe &other);
		~PmergeMe();

		void	run(int argc, char **argv);

	private:
		std::vector<int>	_vec;
		std::deque<int>		_deq;

		static bool	isValidNumber(const std::string &str);
		static int	toInt(const std::string &str);
		static void	checkArgs(int argc, char **argv);

		template <typename T>
		static void	printSequence(const std::string &prefix, const T &container)
		{
			std::cout << prefix;
			for (typename T::const_iterator it = container.begin(); it != container.end(); ++it)
				std::cout << " " << *it;
			std::cout << std::endl;
		}
		static double	getTimeMicro();

		static size_t				jacobsthal(size_t n);
		static std::vector<size_t>	buildInsertionOrder(size_t nbPairs);

		/* vector */
		void	sortVector(std::vector<int> &seq);
		static void	makePairsVector(const std::vector<int> &seq,
						std::vector<std::pair<int, int> > &pairs,
						bool &hasStraggler, int &straggler);
		void	sortPairsByWinnerVector(std::vector<std::pair<int, int> > &pairs);
		static void	insertPendVector(std::vector<int> &mainChain,
						const std::vector<std::pair<int, int> > &pairs);
		static size_t	binaryInsertVector(std::vector<int> &chain, int value, size_t end);

		/* deque  */
		void	sortDeque(std::deque<int> &seq);
		static void	makePairsDeque(const std::deque<int> &seq,
						std::deque<std::pair<int, int> > &pairs,
						bool &hasStraggler, int &straggler);
		void	sortPairsByWinnerDeque(std::deque<std::pair<int, int> > &pairs);
		static void	insertPendDeque(std::deque<int> &mainChain,
						const std::deque<std::pair<int, int> > &pairs);
		static size_t	binaryInsertDeque(std::deque<int> &chain, int value, size_t end);
};

#endif
