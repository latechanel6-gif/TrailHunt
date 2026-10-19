#ifndef EDGE_H
#define EDGE_H

struct Edge
{
  int to = 0;
  double distance = 0.0;
  double ascent = 0.0;
  double descent = 0.0;
  double estimatedTime = 0.0;
};

#endif
