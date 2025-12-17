#ifndef RECCHECK
#include <iostream>
#include <vector>
#include <string>
#include <set>
#include <random>
#include <iomanip>
#include <fstream>
#include <exception>
#endif

#include "boggle.h"

std::vector<std::vector<char> > genBoard(unsigned int n, int seed)
{
	//random number generator
	std::mt19937 r(seed);

	//scrabble letter frequencies
	int freq[26] = {9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1};
	std::vector<char> letters;
	for(char c='A'; c<='Z';c++)
	{
		for(int i=0;i<freq[c-'A'];i++)
		{
			letters.push_back(c);
		}
	}
	std::vector<std::vector<char> > board(n);
	for(unsigned int i=0;i<n;i++)
	{
		board[i].resize(n);
		for(unsigned  int j=0;j<n;j++)
		{
			board[i][j] = letters[(r() % letters.size())];
		}
	}
	return board;
}

void printBoard(const std::vector<std::vector<char> >& board)
{
	unsigned int n = board.size();
	for(unsigned int i=0;i<n;i++)
	{
		for(unsigned int j=0;j<n;j++)
		{
			std::cout << std::setw(2) << board[i][j];
		}
		std::cout << std::endl;
	}
}

std::pair<std::set<std::string>, std::set<std::string> > parseDict(std::string fname)
{
	std::ifstream dictfs(fname.c_str());
	if(dictfs.fail())
	{
		throw std::invalid_argument("unable to open dictionary file");
	}
	std::set<std::string> dict;
	std::set<std::string> prefix;
	std::string word;
	while(dictfs >> word)
	{
		dict.insert(word);

		// FIX: avoid unsigned underflow; insert all proper prefixes
		// e.g., for "EARS": "E", "EA", "EAR"
		for(size_t i = 1; i < word.size(); i++)
		{
			prefix.insert(word.substr(0, i));
		}
	}
	prefix.insert("");
	return std::make_pair(dict, prefix);
}

std::set<std::string> boggle(const std::set<std::string>& dict,
                             const std::set<std::string>& prefix,
                             const std::vector<std::vector<char> >& board)
{
	std::set<std::string> result;
	for(unsigned int i=0;i<board.size();i++)
	{
		for(unsigned int j=0;j<board.size();j++)
		{
			boggleHelper(dict, prefix, board, "", result, i, j, 0, 1); // right
			boggleHelper(dict, prefix, board, "", result, i, j, 1, 0); // down
			boggleHelper(dict, prefix, board, "", result, i, j, 1, 1); // down-right diagonal
		}
	}
	return result;
}

/*
  Returns: true iff there exists a dictionary word at or beyond this position
  along the fixed direction (dr, dc). This lets us insert ONLY the longest
  word: we insert current word only when no longer dictionary word exists
  further down the line.
*/
bool boggleHelper(const std::set<std::string>& dict,
                  const std::set<std::string>& prefix,
                  const std::vector<std::vector<char> >& board,
                  std::string word,
                  std::set<std::string>& result,
                  unsigned int r, unsigned int c,
                  int dr, int dc)
{
	const int n = static_cast<int>(board.size());
	const int ir = static_cast<int>(r);
	const int ic = static_cast<int>(c);

	// bounds
	if(ir < 0 || ic < 0 || ir >= n || ic >= n) return false;

	// extend the word by this cell
	word.push_back(board[r][c]);

	const bool isWord = (dict.find(word) != dict.end());
	const bool isPref = (prefix.find(word) != prefix.end());

	// dead end: neither a word nor a prefix => cannot continue
	if(!isWord && !isPref) return false;

	// recurse only if it can possibly extend (isPref)
	bool foundLongerWord = false;
	if(isPref)
	{
		int nr = ir + dr;
		int nc = ic + dc;
		if(nr >= 0 && nc >= 0 && nr < n && nc < n)
		{
			foundLongerWord = boggleHelper(dict, prefix, board, word, result,
			                               static_cast<unsigned int>(nr),
			                               static_cast<unsigned int>(nc),
			                               dr, dc);
		}
	}

	// insert ONLY if there is no longer dictionary word further down
	if(isWord && !foundLongerWord)
	{
		result.insert(word);
	}

	// Tell caller whether any dictionary word exists from here down
	return isWord || foundLongerWord;
}