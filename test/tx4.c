int nfact(int n)
{
  if (n <= 2)
    return 2;
  return n * nfact(n - 1);
}
int main()
{
  int ix, n;
  n = 4;
  /*
  ix = nfact(n);
  */
  cout << n << "! ==" << nfact(n) << endl;
}
