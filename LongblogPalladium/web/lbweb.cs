using System;
using System.Collections;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Runtime.Remoting;
using System.Text;
using System.Web;
using System.Web.Hosting;

public class Host : MarshalByRefObject
{
    public override object InitializeLifetimeService() { return null; }

    public byte[] Process(string verb, string page, string query, string contentType, byte[] body)
    {
        Worker w = new Worker(verb, page, query, contentType, body);
        HttpRuntime.ProcessRequest(w);
        return w.Response();
    }
}

class Worker : SimpleWorkerRequest
{
    string verb, contentType;
    byte[] body;
    int status = 200;
    string statusText = "OK";
    StringBuilder headers = new StringBuilder();
    MemoryStream output = new MemoryStream();

    public Worker(string verb, string page, string query, string contentType, byte[] body)
        : base(page, query, TextWriter.Null)
    {
        this.verb = verb;
        this.contentType = contentType;
        this.body = body;
    }

    public override string GetHttpVerbName() { return verb; }

    public override string GetKnownRequestHeader(int index)
    {
        if (index == HeaderContentType) return contentType;
        if (index == HeaderContentLength) return body.Length.ToString();
        return null;
    }

    public override byte[] GetPreloadedEntityBody() { return body; }
    public override bool IsEntireEntityBodyIsPreloaded() { return true; }

    public override void SendStatus(int statusCode, string statusDescription)
    {
        status = statusCode;
        statusText = statusDescription;
    }

    public override void SendKnownResponseHeader(int index, string value)
    {
        headers.AppendFormat("{0}: {1}\r\n", GetKnownResponseHeaderName(index), value);
    }

    public override void SendUnknownResponseHeader(string name, string value)
    {
        headers.AppendFormat("{0}: {1}\r\n", name, value);
    }

    public override void SendResponseFromMemory(byte[] data, int length)
    {
        output.Write(data, 0, length);
    }

    public byte[] Response()
    {
        string head = String.Format("HTTP/1.0 {0} {1}\r\n{2}Content-Length: {3}\r\nConnection: close\r\n\r\n",
                                    status, statusText, headers, output.Length);
        byte[] h = Encoding.ASCII.GetBytes(head);
        byte[] all = new byte[h.Length + output.Length];
        h.CopyTo(all, 0);
        output.ToArray().CopyTo(all, h.Length);
        return all;
    }
}

class LbWeb
{
    static string dir;
    static Host host;

    static Host NewHost()
    {
        return (Host)ApplicationHost.CreateApplicationHost(typeof(Host), "/", dir);
    }

    [STAThread]
    static void Main(string[] args)
    {
        dir = Path.GetFullPath(args.Length > 0 ? args[0] : ".");
        host = NewHost();
        TcpListener listener = new TcpListener(IPAddress.Loopback, 8080);
        listener.Start();
        Console.WriteLine("Longblog at http://localhost:8080/ serving {0}", dir);

        while (true)
        {
            Socket s = listener.AcceptSocket();
            try { Serve(s); }
            catch (Exception ex) { Console.WriteLine(ex.ToString()); }
            finally { s.Close(); }
        }
    }

    static void Serve(Socket s)
    {
        MemoryStream raw = new MemoryStream();
        byte[] buf = new byte[4096];
        int headerEnd = -1;
        while (headerEnd < 0)
        {
            int n = s.Receive(buf);
            if (n <= 0) return;
            raw.Write(buf, 0, n);
            headerEnd = IndexOf(raw.ToArray(), "\r\n\r\n");
        }
        byte[] all = raw.ToArray();
        string[] lines = Encoding.ASCII.GetString(all, 0, headerEnd).Split('\n');
        string[] requestLine = lines[0].Trim().Split(' ');
        string verb = requestLine[0];
        string url = requestLine[1];

        string contentType = null;
        int contentLength = 0;
        for (int i = 1; i < lines.Length; i++)
        {
            string line = lines[i].Trim();
            int colon = line.IndexOf(':');
            if (colon < 0) continue;
            string name = line.Substring(0, colon).ToLower();
            string value = line.Substring(colon + 1).Trim();
            if (name == "content-type") contentType = value;
            if (name == "content-length") contentLength = Int32.Parse(value);
        }

        int bodyStart = headerEnd + 4;
        while (all.Length - bodyStart < contentLength)
        {
            int n = s.Receive(buf);
            if (n <= 0) break;
            raw.Write(buf, 0, n);
            all = raw.ToArray();
        }
        byte[] body = new byte[Math.Min(contentLength, all.Length - bodyStart)];
        Array.Copy(all, bodyStart, body, 0, body.Length);

        string page = url, query = "";
        int q = url.IndexOf('?');
        if (q >= 0) { page = url.Substring(0, q); query = url.Substring(q + 1); }
        page = page.TrimStart('/');
        if (page == "") page = "Default.aspx";

        byte[] response;
        try { response = host.Process(verb, page, query, contentType, body); }
        catch (AppDomainUnloadedException)
        {
            Console.WriteLine("(new AppDomain)");
            host = NewHost();
            response = host.Process(verb, page, query, contentType, body);
        }
        catch (RemotingException)
        {
            Console.WriteLine("(new host)");
            host = NewHost();
            response = host.Process(verb, page, query, contentType, body);
        }
        string status = Encoding.ASCII.GetString(response, 0, Math.Min(response.Length, 40)).Split('\r')[0];
        Console.WriteLine("{0} /{1} -> {2}", verb, page, status);
        s.Send(response);
    }

    static int IndexOf(byte[] data, string pattern)
    {
        byte[] p = Encoding.ASCII.GetBytes(pattern);
        for (int i = 0; i + p.Length <= data.Length; i++)
        {
            int j = 0;
            while (j < p.Length && data[i + j] == p[j]) j++;
            if (j == p.Length) return i;
        }
        return -1;
    }
}
