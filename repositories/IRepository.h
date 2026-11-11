#ifndef IREPOSITORY_H
#define IREPOSITORY_H

#include <vector>

template <typename T> class IRepository
{
public:
  virtual ~IRepository () = default;

  virtual std::vector<T> getAll () const = 0;

  virtual T getById (int id) const = 0;

  virtual int add (const T &item) = 0;

  virtual bool remove (int id) = 0;
};

#endif // IREPOSITORY_H
