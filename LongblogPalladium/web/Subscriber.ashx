<%@ WebHandler Language="C#" Class="SubscriberHandler" %>
using System;
using System.Text;
using System.Web;
using System.Storage;
using Longblog;

// Gives the subscriber-only entries to the reader agent only. GET hands out a nonce;
// POST carries the agent's quote over it and is answered with the entries as UTF-16 text.
public class SubscriberHandler : IHttpHandler
{
    public bool IsReusable { get { return true; } }

    public void ProcessRequest(HttpContext context)
    {
        if (context.Request.HttpMethod != "POST")
        {
            context.Response.ContentType = "application/octet-stream";
            context.Response.BinaryWrite(Attestation.NewNonce());
            return;
        }

        string refusal;
        if (Attestation.Check(Attestation.Body(context.Request), "lbreader", out refusal) == null)
        {
            context.Response.ContentType = "text/plain";
            context.Response.StatusCode = 403;
            context.Response.Write(refusal);
            return;
        }

        StringBuilder text = new StringBuilder();
        using (ItemContext ic = ItemContext.Open())
        {
            ic.UseRelationshipDataModel = true;

            foreach (Entry en in Entry.GetSearcher(ic).FindAll(new SortOption("Published", SortOrder.Descending)))
            {
                if (!en.Audience.HasValue || en.Audience.Value != "subscribers") continue;
                // one entry to a paragraph: the trusted text box has no line breaks
                if (text.Length > 0) text.Append("     ***     ");
                text.Append(en.Published.Value.ToString("MMMM d, yyyy") + ". ");
                text.Append(en.Title.Value.ToUpper() + ". ");
                text.Append(en.Body.Value);
            }
        }
        if (text.Length == 0) text.Append("There are no subscriber-only entries.");

        context.Response.ContentType = "application/octet-stream";
        context.Response.BinaryWrite(Encoding.Unicode.GetBytes(text.ToString()));
    }
}
