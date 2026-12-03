extern int dep_func(int x);

int resident_func(int x);
int resident_func(int x)
{
	return 2 * dep_func(x);
}
