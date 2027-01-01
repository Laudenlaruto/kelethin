// srs/VIDnasInit.

struct sceDNAS2Status;

extern "C" {
int sceDNAS2AuthInstall();
int sceDNAS2GetStatus(sceDNAS2Status *status);
int sceDNAS2Shutdown();
}

int VIDnasAuthInstall()
{
    return sceDNAS2AuthInstall();
}

int VIDnasGetStatus(sceDNAS2Status *status)
{
    return sceDNAS2GetStatus(status);
}

int VIDnasShutdown()
{
    return sceDNAS2Shutdown();
}
