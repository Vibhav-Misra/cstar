int aa(int ix)
{
  cout << "aa" << ix << endl;
  return ix + 1;
}
int bb(int ix)
{
  cout << "bb" << ix << endl;
  return ix + 1;
}
int cc(int ix)
{
  cout << "cc" << ix << endl;
  return ix + 1;
}
int dd(int ix)
{
  cout << "dd" << ix << endl;
  return ix + 1;
}
int main()
{
  int ix, rt, lim;
  lim = 2;
  forall ix = 1 to lim do
  {
    rt = dd(cc(bb(aa(ix))));
    cout << "value from" << ix << " :" << rt << endl;
  }
}
