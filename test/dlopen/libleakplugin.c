extern int resident_func(int x);

int plugin_func(int x);
int plugin_func(int x)
{
	return resident_func(x) - 2;
}
