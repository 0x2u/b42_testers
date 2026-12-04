/* malloc echoue au 1er appel, puis au 2e... (si ton ft_printf en utilise) : pas de plantage, pas de fuite, pas d'affichage faux */
#include "tester.h"

int	main(void)
{
	char	want[256];
	int		wret;
	int		ret;
	int		k;
	int		triggered;
	int		x;

	wret = ref_snprintf(want, sizeof(want), "%d|%s|%x|%X|%u|%c|%i|%%|%p",
			-42, "str", 255u, 255u, 3000000000u, 'z', INT_MIN, (void *)&x);
	k = 1;
	while (k < 300)
	{
		malloc_fail_at(k);
		capture_start();
		ret = ft_printf("%d|%s|%x|%X|%u|%c|%i|%%|%p", -42, "str", 255u, 255u,
				3000000000u, 'z', INT_MIN, (void *)&x);
		capture_stop();
		triggered = g_malloc_failed;
		malloc_fail_at(0);
		if (!triggered)
			break ;
		info("le malloc numero %d echoue : ft_printf doit renvoyer -1 (ou afficher tout, juste)", k);
		CHECK(ret == -1 || ((size_t)g_got_len == (size_t)wret
				&& memcmp(g_got, want, (size_t)wret) == 0 && ret == wret));
		k++;
	}
	return (test_end());
}
